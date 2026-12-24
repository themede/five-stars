// =============================================================================
//  body_core_director.cpp - who has the body, and how it changes hands.
//
//  A person walks, something happens, the parts have them, and in the end the
//  gait has them again, in the game's own order of a frame. Nothing may jump at
//  either end; one skill runs at a time and is begun once; a person far away is
//  the old Knockdown to the last bit.
//
//  Build: node tools\phys\ctest.js body_core_director --wx --dir build_body_core
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_core_director.cpp
//       src\body\BodyDirector.cpp src\body\ActiveBody.cpp src\body\BodyTypes.cpp
//       src\body\Balance.cpp src\body\Stumble.cpp src\body\GetUp.cpp src\body\BalancePose.cpp
//       src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp src\body\Tumble.cpp src\body\AirReact.cpp src\body\Dive.cpp
//       src\body\HitReact.cpp src\body\Collapse.cpp src\body\CarHit.cpp
//       src\anim\Knockdown.cpp src\anim\Vault.cpp src\anim\Skeleton.cpp src\anim\Locomotion.cpp
//       src\game\Character.cpp src\game\Physique.cpp src\game\CarContact.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\render\MeshBuilder.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\body_core_director.exe
// =============================================================================
#include <cstring>
#include <memory>
#include <vector>
#include "body_core_game.h"

static const char* only = nullptr;
static bool wanted(const char* s) { return !only || !std::strcmp(only, s); }
static Vec3 away(float a) { return Vec3(std::sin(a), 0.0f, std::cos(a)); }

// How far each bone was from where its own speed was taking it.
struct Jerk {
    Pose a, b;
    int n = 0;
    float last = 0.0f;
    int bone = 0;
    float frame(const Pose& p) {
        last = 0.0f;
        if (n >= 2)
            for (int i = 1; i < kHumanSkinBoneCount; ++i) {
                const size_t k = (size_t)i;
                const float d = length(p.worldPos[k] - b.worldPos[k] * 2.0f + a.worldPos[k]);
                if (d > last) { last = d; bone = i; }
            }
        a = b; b = p; ++n;
        return last;
    }
};

// ------------------------------------------------------------- the hand-over ----
static void testHands() {
    std::printf("[the body changes hands]\n");
    for (int far = 0; far < 2; ++far)
        for (int rate : kRates) {
            const float dt = 1.0f / (float)rate;
            Worst in, out, gaitIn;
            float lost = 0.0f;
            int came = 0, runs = 0;
            for (const BodySize& size : kBodies)
                for (int gait = 0; gait < 3; ++gait)
                    for (int phase = 0; phase < 4; ++phase) {
                        Stage st;
                        const Vec3 at = far ? Vec3(1000, 0, 1000) : Vec3();
                        st.build();
                        Folk f;
                        f.init(&st.phys, nullptr, size, at);
                        f.go = Vec3(0, 0, 1);
                        f.gait = gait;
                        Jerk j;
                        float own = 0.0f;
                        const float when = 1.2f + 0.11f * (float)phase;
                        while (f.t < when) {
                            st.phys.step(dt);
                            f.frame(dt);
                            const float d = j.frame(f.pose);
                            if (f.t > 0.8f) own = std::max(own, d);
                        }
                        // Something with no push in it, so that all there is to
                        // see is the change of hands.
                        st.phys.step(dt);
                        BodyEvent e;
                        e.kind = BodyEventKind::Push;
                        f.fall.start(f.ctrl, BodyMode::Balance, e);
                        f.frame(dt);
                        ++runs;
                        const float d = j.frame(f.pose);
                        in.take(d, f.rig.skel.bones[(size_t)j.bone].name.c_str(), when);
                        gaitIn.take(own, "gait", when);
                        f.go = Vec3();
                        // ... and back.
                        while (f.fall.active() && f.t < when + 8.0f) { st.phys.step(dt); f.frame(dt); j.frame(f.pose); }
                        if (f.fall.active()) continue;
                        ++came;
                        const Vec3 hip = f.pose.worldPos[(size_t)f.rig.pelvis];
                        lost = std::max(lost, lengthXZ(hip - f.ctrl.state().pos));
                        const float back = f.t;
                        while (f.t < back + 0.4f) {
                            st.phys.step(dt);
                            f.frame(dt);
                            const float g = j.frame(f.pose);
                            out.take(g, f.rig.skel.bones[(size_t)j.bone].name.c_str(), f.t - back);
                        }
                    }
            char s[160];
            std::snprintf(s, sizeof s, "%d fps, %s: gait to parts, off a bone's own path, cm", rate, far ? "1 km" : "origin");
            // A frame is dt long and a leg's own acceleration goes with its square.
            range(in, 100.0, 0.0, std::max(1.0, 100.0 * (double)gaitIn), s);
            std::snprintf(s, sizeof s, "%d fps, %s: ... and the gait's own worst was, cm", rate, far ? "1 km" : "origin");
            range(gaitIn, 100.0, 0.0, 99.0, s);
            std::snprintf(s, sizeof s, "%d fps, %s: parts to gait, cm", rate, far ? "1 km" : "origin");
            range(out, 100.0, 0.0, std::max(1.0, 100.0 * (double)gaitIn), s);
            std::snprintf(s, sizeof s, "%d fps, %s: came back to the gait, of %d", rate, far ? "1 km" : "origin", runs);
            range(came, runs, runs, s);
            std::snprintf(s, sizeof s, "%d fps, %s: the hips from over the controller then, m", rate, far ? "1 km" : "origin");
            range(lost, 0.0, 0.10, s);
        }
}

// ----------------------------------------------------------- the whole way ----
struct Story { const char* what; float J; int gait; };
static void testStory() {
    std::printf("[pushed, down, up again and away]\n");
    const Story story[4] = { { "60 N s standing", 60.0f, -1 }, { "60 N s walking", 60.0f, 0 },
                             { "180 N s standing", 180.0f, -1 }, { "180 N s walking", 180.0f, 0 } };
    for (const Story& y : story)
        for (int far = 0; far < 2; ++far) {
            int runs = 0, fell = 0, stood = 0, sane = 0, landed = 0;
            float slowest = 0.0f, hardest = 0.0f, joint = 0.0f;
            std::string odd;
            for (const BodySize& size : kBodies)
                for (int rate : kRates)
                    for (int k = 0; k < 4; ++k) {
                        const float dt = 1.0f / (float)rate;
                        Stage st;
                        st.build();
                        Folk f;
                        f.init(&st.phys, nullptr, size, far ? Vec3(1000, 0, 1000) : Vec3(), 0.0f, 7u + (uint32_t)k * 13u);
                        if (y.gait >= 0) { f.go = Vec3(0, 0, 1); f.gait = y.gait; }
                        while (f.t < 1.0f) { st.phys.step(dt); f.frame(dt); }
                        st.phys.step(dt);
                        // The same push for its weight.
                        f.fall.hit(f.ctrl, away(HALF_PI * (float)k + 0.3f) * (y.J * size.mass / 73.7f), 0.74f * size.height);
                        bool ok = true, down = false;
                        do {
                            f.frame(dt);
                            down = down || f.fall.grounded();
                            joint = std::max(joint, f.fall.physical() ? f.fall.parts()->poseExcess(f.pose) : 0.0f);
                            for (const Vec3& p : f.pose.worldPos) ok = ok && std::isfinite(p.x + p.y + p.z);
                            st.phys.step(dt);
                        } while (f.t < 12.0f && ok);
                        ++runs;
                        sane += ok ? 1 : 0;
                        fell += down ? 1 : 0;
                        landed += (f.landings > 0) == down ? 1 : 0;
                        hardest = std::max(hardest, f.landing);
                        if (!f.fall.active()) { ++stood; slowest = std::max(slowest, f.upAt - 1.0f); }
                        else if (odd.size() < 400) odd += "\n        " + f.trail;
                    }
            char s[160];
            const bool big = y.J > 100.0f;
            std::snprintf(s, sizeof s, "%s%s: went down, of %d", y.what, far ? ", 1 km" : "", runs);
            range(fell, big ? runs : 0, big ? runs : 0, s);
            std::snprintf(s, sizeof s, "%s%s: walking again within 11 s", y.what, far ? ", 1 km" : "");
            range(stood, runs, runs, s);
            if (!odd.empty()) std::printf("        not:%s\n", odd.c_str());
            std::snprintf(s, sizeof s, "%s%s: the slowest, s", y.what, far ? ", 1 km" : "");
            range(slowest, 0.0, big ? 9.0 : 5.0, s);
            std::snprintf(s, sizeof s, "%s%s: landings told when there was one, and numbers finite", y.what, far ? ", 1 km" : "");
            range(std::min(landed, sane), runs, runs, s);
            if (big) {
                std::snprintf(s, sizeof s, "%s%s: hardest landing told, m/s", y.what, far ? ", 1 km" : "");
                range(hardest, 1.0, 7.5, s);
            }
            std::snprintf(s, sizeof s, "%s%s: worst drawn joint past its limit, deg", y.what, far ? ", 1 km" : "");
            range(joint * 57.2958, 0.0, 5.0, s);
        }
}

// ------------------------------------------------------------ entry points ----
static void testEntries() {
    std::printf("[every name Knockdown has]\n");
    const float dt = 1.0f / 60.0f;
    auto walkUp = [&](Stage& st, Folk& f, BodyCompany* c, int gait) {
        st.build();
        f.init(&st.phys, c, kBodies[1], Vec3());
        f.go = Vec3(0, 0, 1);
        f.gait = gait;
        while (f.t < 1.5f) { st.phys.step(dt); f.frame(dt); }
        st.phys.step(dt);
    };
    auto run = [&](Stage& st, Folk& f, float until) {
        f.frame(dt);
        while (f.t < until) { st.phys.step(dt); f.frame(dt); }
    };
    {
        Stage st; Folk f;
        walkUp(st, f, nullptr, 0);
        const HitResult r = f.fall.hit(f.ctrl, Vec3(20, 0, 0), 1.3f);
        range((int)r, (int)HitResult::None, (int)HitResult::None, "hit: 20 N s is not felt by the feet");
        range(f.fall.active() ? 1 : 0, 0, 0, "... and the gait goes on");
    }
    {
        Stage st; Folk f;
        walkUp(st, f, nullptr, 0);
        const HitResult r = f.fall.strike(f.ctrl, Vec3(2.0f, 0, 0), 0.5f);
        range((int)r, (int)HitResult::Stagger, (int)HitResult::Fall, "strike at 2 m/s: a shove");
        run(st, f, 9.0f);
        range(f.fall.active() ? 1 : 0, 0, 0, "... walking again");
        std::printf("        %s\n", f.trail.c_str());
    }
    {
        Stage st; Folk f;
        walkUp(st, f, nullptr, 0);
        const HitResult r = f.fall.strike(f.ctrl, Vec3(6.0f, 0, 0), 0.5f);
        range((int)r, (int)HitResult::Fall, (int)HitResult::Fall, "strike at 6 m/s: down");
        const float x0 = f.ctrl.state().pos.x;
        run(st, f, 1.9f);
        const float vx = f.fall.sense().comVel.x;
        run(st, f, 14.0f);
        range(vx, 1.5, 6.5, "... carried along by it, m/s after 0.4 s");
        range(f.ctrl.state().pos.x - x0, 1.0, 7.0, "... so far, m");
        range(f.fall.active() ? 1 : 0, 0, 0, "... walking again");
        std::printf("        %s\n", f.trail.c_str());
    }
    {
        Stage st; Folk f;
        walkUp(st, f, nullptr, 2);
        const HitResult r = f.fall.trip(f.ctrl, 1.0f);
        range((int)r, (int)HitResult::Stagger, (int)HitResult::Fall, "trip at a sprint");
        range((int)f.fall.trip(f.ctrl, 1.0f), (int)HitResult::None, (int)HitResult::None, "... only once");
        run(st, f, 14.0f);
        range(f.landings, 1, 9, "... meets the ground");
        range(f.fall.active() ? 1 : 0, 0, 0, "... walking again");
        std::printf("        %s\n", f.trail.c_str());
    }
    {
        // What the game does with somebody in shock.
        Stage st; Folk f;
        walkUp(st, f, nullptr, 0);
        f.fall.trip(f.ctrl, 1.0f);
        f.frame(dt);
        bool up = false;
        while (f.t < 9.0f) { st.phys.step(dt); f.fall.holdDown(); f.frame(dt); if (f.t > 3.0f) up = up || !f.fall.grounded(); }
        range(up ? 1 : 0, 0, 0, "holdDown each frame: stays on the ground");
        run(st, f, 19.0f);
        range(f.fall.active() ? 1 : 0, 0, 0, "... and gets up when it stops");
        std::printf("        %s\n", f.trail.c_str());
    }
    {
        Stage st; Folk f;
        walkUp(st, f, nullptr, 0);
        f.conscious = false;
        run(st, f, 6.0f);
        range(f.fall.mode() == BodyMode::Limp && f.fall.grounded() ? 1 : 0, 1, 1, "fainted: limp and on the ground");
        f.conscious = true;
        run(st, f, 20.0f);
        range(f.fall.active() ? 1 : 0, 0, 0, "... came to, and walks");
        std::printf("        %s\n", f.trail.c_str());
    }
    {
        Stage st; Folk f; BodyCompany c;
        walkUp(st, f, &c, 0);
        f.alive = false; f.health = 0.0f;
        f.fall.hit(f.ctrl, Vec3(0, 0, -60), 1.3f);
        run(st, f, 2.0f);
        range(c.awake, 1, 1, "shot dead: one body awake");
        run(st, f, 12.0f);
        range(f.fall.parts()->asleep() ? 1 : 0, 1, 1, "... asleep after ten seconds");
        range(c.awake, 0, 0, "... and nobody is");
        const Vec3 p0 = f.pose.worldPos[(size_t)f.rig.pelvis];
        run(st, f, 30.0f);
        range(length(f.pose.worldPos[(size_t)f.rig.pelvis] - p0), 0.0, 0.001, "... lies where it was, m");
        f.fall.reset();
        range(f.fall.active() || f.fall.physical() ? 1 : 0, 0, 0, "reset: the gait has it");
    }
}

// --------------------------------------------------------- one at a time ------
struct Tracer final : BodyBehaviour {
    BodyMode m, then = BodyMode::Fall, seen = BodyMode::Animated;
    BodyMode also = BodyMode::Animated;
    float bend = 0.0f, len = 0.5f, t = 0.0f;
    int begins = 0, updates = 0;
    static Tracer* running;
    static int mixed;
    const HumanRig* rig = nullptr;
    explicit Tracer(BodyMode mode) : m(mode) {}
    BodyMode mode() const override { return m; }
    void begin(const BodySense&, const BodyEvent&) override { ++begins; t = 0.0f; running = this; }
    BodyMode update(const BodySense&, float dt, BodyGoal& g) override {
        if (running != this) ++mixed;
        ++updates;
        t += dt;
        g.aid = 1.0f;
        for (int i = 0; i < 2; ++i) g.pose.localRot[(size_t)rig->lowerarm[i]] = Quat::rotX(-bend) * g.pose.localRot[(size_t)rig->lowerarm[i]];
        if (t < len) return m;
        if (also != BodyMode::Animated && m != also) { m = also; t = 0.0f; return m; }
        return then;
    }
};
Tracer* Tracer::running = nullptr;
int Tracer::mixed = 0;

static void testTurns() {
    std::printf("[one skill at a time]\n");
    const float dt = 1.0f / 60.0f;
    Stage st;
    st.build();
    Folk f;
    f.init(&st.phys, nullptr, kBodies[1], Vec3());
    BodyDirector d;
    Tracer a(BodyMode::Balance), b(BodyMode::Fall), c(BodyMode::Lie);
    a.rig = b.rig = c.rig = &f.rig;
    a.then = BodyMode::Fall; a.bend = 0.1f;
    b.then = BodyMode::Lie;  b.bend = 1.3f;
    c.then = BodyMode::Animated; c.also = BodyMode::Rise; c.bend = 0.2f;
    d.init(&f.rig, 3u);
    d.setBody(f.phys);
    d.setWorld(&st.phys);
    d.use(&a, BodyMode::Balance);
    d.use(&b, BodyMode::Fall);
    d.use(&c, BodyMode::Lie);
    d.use(&c, BodyMode::Rise);
    Pose p = f.pose;
    for (int i = 0; i < 30; ++i) { st.phys.step(dt); f.loco.update(f.ctrl.state(), dt, p); d.after(dt, f.ctrl, p); }
    BodyEvent e;
    d.start(f.ctrl, BodyMode::Balance, e);
    std::string trail;
    BodyMode m = BodyMode::Animated;
    float spin = 0.0f;
    float bent = 0.0f;
    for (int i = 0; i < 240 && d.active(); ++i) {
        d.update(dt, f.ctrl, p);
        if (d.mode() != m) { m = d.mode(); trail += std::string(trail.empty() ? "" : ">") + bodyModeName(m); }
        const float now = std::acos(clampf(dot(normalize(p.worldPos[(size_t)f.rig.upperarm[0]] - p.worldPos[(size_t)f.rig.lowerarm[0]]),
                                               normalize(p.worldPos[(size_t)f.rig.hand[0]] - p.worldPos[(size_t)f.rig.lowerarm[0]])), -1.0f, 1.0f));
        if (i > 3) spin = std::max(spin, std::fabs(now - bent) / dt);
        bent = now;
        st.phys.step(dt);
    }
    std::printf("        %s\n", trail.c_str());
    range(a.begins * 100 + b.begins * 10 + c.begins, 111, 111, "each begun once, the one with two modes too");
    range(Tracer::mixed, 0, 0, "asked while another one had the body");
    range(d.active() ? 1 : 0, 0, 0, "handed back at the end");
    range(spin, 2.0, 25.0, "an elbow goes 70 degrees over to the next one's pose at, rad/s");
}

// ---------------------------------------------------------------- far away ----
static void testFar() {
    std::printf("[far away it is the old Knockdown]\n");
    const float dt = 1.0f / 60.0f;
    Stage st;
    st.build();
    BodyCompany c;
    c.eye = Vec3(80, 1.7f, 0);
    HumanRig rig;
    rig.build(kBodies[1].height);
    const Physique ph = person(kBodies[1]);
    int same = 0, all = 0;
    for (int kind = 0; kind < 4; ++kind) {
        Folk f;
        f.init(&st.phys, &c, kBodies[1], Vec3(), 0.4f, 99u);
        Character ctrl;
        ctrl.init(Vec3(), 0.4f);
        ctrl.applyPhysique(ph);
        Knockdown k;
        k.init(&rig, 99u);
        k.setBody(ph);
        Pose p = f.pose;
        const Vec3 J(kind == 1 ? 180.0f : 60.0f, 0, 30.0f);
        if (kind < 2) { f.fall.hit(f.ctrl, J, 1.3f); k.hit(ctrl, J, 1.3f); }
        if (kind == 2) { f.fall.strike(f.ctrl, Vec3(5, 0, 0), 0.5f); k.strike(ctrl, Vec3(5, 0, 0), 0.5f); }
        if (kind == 3) { f.fall.knock(f.ctrl, Vec3(0, 0, 4), 1.2f); k.knock(ctrl, Vec3(0, 0, 4), 1.2f); }
        for (int i = 0; i < 400; ++i) {
            if (f.fall.active()) f.fall.update(dt, f.ctrl, f.pose);
            if (k.active()) k.update(dt, ctrl, p);
            ++all;
            bool eq = f.fall.active() == k.active() && f.fall.phase() == k.phase() && f.fall.grounded() == k.grounded() &&
                      f.fall.landingSpeed() == k.landingSpeed() && f.fall.consumeLanded() == k.consumeLanded();
            for (size_t b = 0; b < p.localRot.size() && eq; ++b) eq = std::memcmp(&p.localRot[b], &f.pose.localRot[b], sizeof(Quat)) == 0;
            same += eq ? 1 : 0;
        }
        if (f.fall.physical()) same = 0;
    }
    range(same, all, all, "frames the same to the last bit");
    // ... and with as many awake as there may be.
    c.eye = Vec3();
    c.most = 3;
    std::vector<std::unique_ptr<Folk>> many;
    for (int i = 0; i < 6; ++i) {
        many.push_back(std::make_unique<Folk>());
        many.back()->init(&st.phys, &c, kBodies[i % 3], Vec3(3.0f * (float)i, 0, 0));
    }
    many[5]->fall.setAlways(true);
    for (auto& f : many) f->frame(dt);
    int real = 0;
    for (int round = 0; round < 6; ++round) {
        many[(size_t)round]->fall.hit(many[(size_t)round]->ctrl, Vec3(0, 0, 200), 1.3f);
        st.phys.step(dt);
        for (auto& f : many) f->frame(dt);
    }
    for (auto& f : many) real += f->fall.physical() ? 1 : 0;
    range(real, 4, 4, "six knocked down, three may be awake and the player: with parts");
    range(many[5]->fall.physical() ? 1 : 0, 1, 1, "... the player is one of them");
    float t = 0.0f;
    for (; t < 14.0f; t += dt) { st.phys.step(dt); for (auto& f : many) f->frame(dt); }
    int up = 0;
    for (auto& f : many) up += f->fall.active() ? 0 : 1;
    range(up, 6, 6, "... all walking again");
    range(c.awake, 0, 0, "... nobody counted twice");
}

// -------------------------------------------------------------- a crowd's vector ----
static void testVector() {
    std::printf("[people in a vector]\n");
    const float dt = 1.0f / 60.0f;
    Stage st;
    st.build();
    HumanRig rig;
    rig.build(1.79f);
    std::vector<BodyPerson> v(2);
    std::vector<Character> body(2);
    Pose p;
    p.init(rig.skel);
    for (size_t i = 0; i < 2; ++i) {
        body[i].init(Vec3(3.0f * (float)i, 0, 0), 0.0f);
        v[i].init(&rig, 5u);
        v[i].setBody(person(kBodies[1]));
        v[i].setWorld(&st.phys);
        v[i].hit(body[i], Vec3(0, 0, 200), 1.3f);
        v[i].update(dt, body[i], p);
    }
    v.resize(20);                                   // moves the two
    bool fine = v[0].physical() && v[1].physical();
    for (int i = 0; i < 60; ++i) { st.phys.step(dt); v[0].update(dt, body[0], p); v[1].update(dt, body[1], p); }
    fine = fine && v[0].grounded() == v[1].grounded() && std::isfinite(p.worldPos[1].x);
    range(fine ? 1 : 0, 1, 1, "moved in the middle of a fall, they go on falling");
    v.clear();
    st.phys.step(dt);
    range(std::isfinite(st.phys.alpha()) ? 1 : 0, 1, 1, "gone in the middle of it, and the world goes on");
}

int main(int argc, char** argv) {
    if (argc > 1) only = argv[1];
    if (wanted("hands")) testHands();
    if (wanted("story")) testStory();
    if (wanted("entries")) testEntries();
    if (wanted("turns")) testTurns();
    if (wanted("far")) testFar();
    if (wanted("vector")) testVector();
    std::printf(g_fail ? "\n%d FAILED\n" : "\nall ok\n", g_fail);
    return g_fail ? 1 : 0;
}
