//  Do the legs get tangled when he goes left and right?
//
//    node tools\phys\ctest.js leg_tangle --wx [--scenes] [--series <n> <hz>]
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\leg_tangle.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\anim\BodyPlan.cpp src\anim\Skeleton.cpp src\render\MeshBuilder.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\leg_tangle.exe
//
//  The player and his own controller, untouched, with the keys a hand presses:
//  A and D back and forth, corners, turning back, side steps with the gun or the
//  fists up, setting off and stopping. Each leg is a thigh, a shin and a shoe with
//  the thickness of the drawn one; measured is how deep one is inside the other,
//  how far a foot stands across the other one, and how a foot moves in one frame.
//  Straight ahead is measured the same way: that is what legs do when all is well.
#include <cstdlib>
#include <cstring>
#include "skeleton_gait.h"

using namespace pm;

namespace {

int bad = 0, checks = 0;

struct Capsule { Vec3 a, b; float r; };

// Nearest distance of two segments.
float apart(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2) {
    const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
    const float a = dot(d1, d1), e = dot(d2, d2), f = dot(d2, r), c = dot(d1, r), b = dot(d1, d2);
    const float den = a * e - b * b;
    float s = den > 1e-9f ? saturate((b * f - c * e) / den) : 0.0f;
    float t = (b * s + f) / std::max(e, 1e-9f);
    if (t < 0.0f) { t = 0.0f; s = saturate(-c / std::max(a, 1e-9f)); }
    else if (t > 1.0f) { t = 1.0f; s = saturate((b - c) / std::max(a, 1e-9f)); }
    return length((p1 + d1 * s) - (p2 + d2 * t));
}
float inside(const Capsule& x, const Capsule& y) { return x.r + y.r - apart(x.a, x.b, y.a, y.b); }

// Half the width of the drawn limb, seen from the front, at a share of its bone.
struct Thickness { float knee = 0, calf = 0, ankle = 0, shoe = 0; };
Thickness thickness() {
    const GaitMesh& m = gaitMesh();
    const HumanRig& r = m.ref;
    Thickness t;
    const float kneeY = r.skel.bindWorldPos[(size_t)r.calf[1]].y, ankleY = r.skel.bindWorldPos[(size_t)r.foot[1]].y;
    const float x = r.skel.bindWorldPos[(size_t)r.calf[1]].x, fx = r.skel.bindWorldPos[(size_t)r.foot[1]].x;
    int nk = 0, nc = 0, na = 0, ns = 0;
    const auto add = [](float& sum, int& n, float v) { sum += v; ++n; };
    for (const SkinVertex& v : m.body.verts) {
        const int b = GaitMesh::mainBone(v);
        const float u = (kneeY - v.pos.y) / (kneeY - ankleY);
        const float w = std::fabs(v.pos.x - x);
        const bool shin = b == r.calf[1] || b == r.thigh[1];
        // Only the inner and the outer side; the front and the back are not width.
        if (shin && w > std::fabs(v.pos.z - r.skel.bindWorldPos[(size_t)r.calf[1]].z)) {
            if (std::fabs(u) < 0.08f) add(t.knee, nk, w);
            if (std::fabs(u - 0.35f) < 0.10f) add(t.calf, nc, w);
            if (std::fabs(u - 0.85f) < 0.10f) add(t.ankle, na, w);
        }
        if ((b == r.foot[1] || b == r.toe[1]) && v.pos.y < 0.05f) { t.shoe = std::max(t.shoe, std::fabs(v.pos.x - fx)); ++ns; }
    }
    t.knee /= (float)std::max(nk, 1); t.calf /= (float)std::max(nc, 1); t.ankle /= (float)std::max(na, 1);
    return t;
}

struct Seen {
    float feet = -9, shins = -9, knees = -9;   // m inside each other
    float cross = -9;                          // m a foot is on the other one's side, both down
    float crossAir = -9;                       // ... whichever is up
    float speed = 0, jerk = 0;                 // m/s of an ankle; its change in one frame
    float stands = 0;                          // a standing sole moved in one frame, m
    float apartMost = 0;                       // m between the ankles
    float at[9] = {};
    float tangled = 0;                         // s with anything more than 1 cm inside
    float hips = 0;                            // m/s the hips rise or fall
    int   steps = 0;
};

struct Scene {
    std::string name;
    int   gait = 1;
    bool  locked = false;          // body held to the camera: gun or fists
    float seconds = 6;
    float (*spin)(float) = nullptr;                // yaw of the camera while locked
    std::function<Vec3(float)> stick;
    int   kind = 0;                                // 0 straight, 1 free, 2 held
};

const Vec3 F(0, 0, 1), R(1, 0, 0), O(0, 0, 0);

std::vector<Scene> scenes() {
    std::vector<Scene> s;
    static const char* const pace[3] = { "walk", "jog", "sprint" };
    const auto add = [&](const std::string& n, int gait, bool locked, int kind, float secs, std::function<Vec3(float)> f) {
        Scene c; c.name = n; c.gait = gait; c.locked = locked; c.kind = kind; c.seconds = secs; c.stick = f;
        s.push_back(c);
    };
    const auto flip = [](float t, float every) { return (int)std::floor(t / every) % 2 ? 1.0f : -1.0f; };
    for (int g = 0; g < 3; ++g) add(std::string(pace[g]) + " straight", g, false, 0, 5, [](float) { return F; });
    for (int g = 0; g < 3; ++g) {
        const std::string p = pace[g];
        for (float every : { 0.20f, 0.35f, 0.60f, 1.0f }) {
            char b[64]; std::snprintf(b, sizeof b, " A/D every %.2f", every);
            add(p + b, g, false, 1, 9, [=](float t) { return R * flip(t, every); });
            std::snprintf(b, sizeof b, " WA/WD every %.2f", every);
            add(p + b, g, false, 1, 9, [=](float t) { return normalize(F + R * flip(t, every)); });
            std::snprintf(b, sizeof b, " W, W+A, W, W+D %.2f", every);
            add(p + b, g, false, 1, 9, [=](float t) {
                const int k = (int)std::floor(t / every) % 4; return normalize(F + R * (k == 1 ? -1.0f : k == 3 ? 1.0f : 0.0f)); });
        }
        for (float side : { -1.0f, 1.0f }) {
            const std::string to = side < 0 ? " left" : " right";
            // The moment in the stride differs every time: 1.83 is no number of steps.
            add(p + " corner 90" + to, g, false, 1, 13, [=](float t) {
                const int k = (int)std::floor(t / 1.83f) % 4; const float a = side * HALF_PI * (float)k;
                return Vec3(std::sin(a), 0, std::cos(a)); });
            add(p + " back 180" + to, g, false, 1, 13, [=](float t) {
                const int k = (int)std::floor(t / 1.83f); const float a = side * (PI - 0.02f) * (float)k;
                return Vec3(std::sin(a), 0, std::cos(a)); });
            add(p + " from standing" + to + ", stop", g, false, 1, 14, [=](float t) {
                const float u = std::fmod(t, 2.0f); const int k = (int)(t / 2.0f);
                return u > 0.7f && u < 1.2f + 0.07f * (float)k ? R * (k % 2 ? -side : side) : O; });
        }
        add(p + " tapping A and D", g, false, 1, 9, [=](float t) {
            return std::fmod(t, 0.45f) < 0.13f ? R * flip(t, 0.45f) : O; });
    }
    for (int g = 0; g < 2; ++g) {
        const std::string p = g ? "gun up, jog" : "held, walk";
        for (float side : { -1.0f, 1.0f }) {
            const std::string to = side < 0 ? " left" : " right";
            add(p + to, g, true, 2, 6, [=](float t) { return t > 0.5f ? R * side : O; });
            add(p + to + " and ahead", g, true, 2, 6, [=](float t) { return t > 0.5f ? normalize(F + R * side) : O; });
            add(p + to + " and back", g, true, 2, 6, [=](float t) { return t > 0.5f ? normalize(R * side - F) : O; });
            add(p + to + ", stops", g, true, 2, 12, [=](float t) {
                const float u = std::fmod(t, 1.7f); return u > 0.6f && u < 1.2f ? R * side : O; });
            add(p + to + ", turning the camera", g, true, 2, 8, [=](float t) {
                const float a = 0.9f * std::sin(t * 1.9f); return Vec3(std::cos(a), 0, -std::sin(a)) * side; });
            s.back().spin = [](float t) { return 0.9f * std::sin(t * 1.9f); };
        }
        for (float every : { 0.20f, 0.35f, 0.60f, 1.0f }) {
            char b[64]; std::snprintf(b, sizeof b, " A/D every %.2f", every);
            add(p + b, g, true, 2, 9, [=](float t) { return R * flip(t, every); });
        }
        add(p + " round the clock", g, true, 2, 12, [=](float t) { return Vec3(std::sin(t), 0, std::cos(t)); });
        add(p + " tapping A and D", g, true, 2, 9, [=](float t) {
            return std::fmod(t, 0.45f) < 0.13f ? R * flip(t, 0.45f) : O; });
        add(p + " straight back", g, true, 2, 5, [](float) { return F * -1.0f; });
        // Running along and the gun goes up: the body turns to the camera under way.
        add(p + ", aims on the run", g, true, 2, 9, [=](float t) { return R * flip(t, 3.0f); });
        s.back().spin = [](float t) { return std::fmod(t, 1.5f) < 0.75f ? 99.0f : 0.0f; };
    }
    return s;
}

Seen run(const Scene& sc, int hz, const Thickness& th, bool series) {
    GaitWalker w;
    w.init(gaitAdult().rig, nullptr, Vec3(), true);
    const HumanRig& r = w.rig;
    const float dt = 1.0f / (float)hz;
    Seen o;
    Vec3 was[2], wasBody, vel[2], soleWas[2]; bool air[2] = {}; float hipWas = 0;
    const int n = (int)(sc.seconds * (float)hz);
    for (int i = 0; i < n; ++i) {
        const float t = (float)i * dt;
        const float cam = sc.spin ? sc.spin(t) : 0.0f;
        const bool lock = sc.locked && cam < 50.0f;
        w.body.setAimLock(lock, cam < 50.0f ? cam : 0.0f);
        w.loco.setAim(lock, Vec3(std::sin(cam), 0, std::cos(cam)));
        GaitCommand g; g.gait = sc.gait; g.dir = sc.stick(t);
        w.step(dt, g);
        const Pose& p = w.pose;
        const CharacterState& cs = w.body.state();
        const Vec3 right(std::cos(cs.yaw), 0, -std::sin(cs.yaw)), fwd(std::sin(cs.yaw), 0, std::cos(cs.yaw));
        Capsule shin[2], calf[2], shoe[2], knee[2];
        Vec3 ankle[2];
        for (int s = 0; s < 2; ++s) {
            const Vec3 H = p.worldPos[(size_t)r.thigh[s]], K = p.worldPos[(size_t)r.calf[s]], A = p.worldPos[(size_t)r.foot[s]];
            const Quat q = p.worldRot[(size_t)r.foot[s]];
            const Vec3 down = rotate(q, Vec3(0, -(r.ankleHeight - 0.035f), 0));
            ankle[s] = A;
            shoe[s] = { A + down + rotate(q, Vec3(0, 0, -0.02f)), A + down + rotate(q, Vec3(0, 0, 0.15f)), th.shoe };
            shin[s] = { lerp(K, A, 0.55f), A, th.ankle };
            calf[s] = { lerp(K, A, 0.10f), lerp(K, A, 0.55f), th.calf };
            knee[s] = { lerp(H, K, 0.65f), lerp(K, A, 0.05f), th.knee };
        }
        const float feet = std::max(inside(shoe[0], shoe[1]), std::max(inside(shoe[0], shin[1]), inside(shoe[1], shin[0])));
        const float shins = std::max(std::max(inside(shin[0], shin[1]), inside(calf[0], calf[1])),
                                     std::max(std::max(inside(shin[0], calf[1]), inside(calf[0], shin[1])),
                                              std::max(inside(shoe[0], calf[1]), inside(calf[0], shoe[1]))));
        const float knees = std::max(inside(knee[0], knee[1]), std::max(inside(knee[0], calf[1]), inside(calf[0], knee[1])));
        const float cross = -dot(ankle[1] - ankle[0], right);
        const bool d0 = !w.loco.legDebug(0).swinging, d1 = !w.loco.legDebug(1).swinging;
        const auto top = [&](float& v, float x, int k) { if (x > v) { v = x; o.at[k] = t; } };
        if (i > 2) {
            top(o.feet, feet, 0); top(o.shins, shins, 1); top(o.knees, knees, 2);
            if (d0 && d1) top(o.cross, cross, 3);
            top(o.crossAir, cross, 4);
            o.apartMost = std::max(o.apartMost, lengthXZ(ankle[0] - ankle[1]));
            if (std::max(feet, std::max(shins, knees)) > 0.010f) o.tangled += dt;
            const float y = p.worldPos[(size_t)r.pelvis].y;
            if (i > 3) top(o.hips, std::fabs(y - hipWas) / dt, 8);
            hipWas = y;
            for (int s = 0; s < 2; ++s) {
                const Vec3 v = (ankle[s] - was[s]) * (1.0f / dt);
                if (i > 3) top(o.speed, length(v), 5);
                if (i > 4) top(o.jerk, length(v - vel[s]), 6);
                vel[s] = v;
                const bool down = !w.loco.legDebug(s).swinging;
                if (down && !air[s] && i > 3) top(o.stands, lengthXZ(w.loco.legDebug(s).contact - soleWas[s]), 7);
                if (down && air[s]) ++o.steps;
                air[s] = !down;
                soleWas[s] = w.loco.legDebug(s).contact;
            }
        }
        if (series) {
            const Vec3 a0 = ankle[0] - cs.pos, a1 = ankle[1] - cs.pos;
            std::printf("%6.3f hip %.3f v%5.2f %5.2f yaw %5.0f w%5.1f run %.2f | L%c %+.2f %+.2f %.2f %4.1fm/s %.2f| R%c %+.2f %+.2f %.2f %4.1fm/s %.2f| in %+.3f %+.3f %+.3f %s\n", t, p.worldPos[(size_t)r.pelvis].y,
                        dot(cs.velocity, right), dot(cs.velocity, fwd), cs.yaw * RAD2DEG, cs.angVel, w.loco.running(),
                        d0 ? '_' : '^', dot(a0, right), dot(a0, fwd), a0.y, length(vel[0]), w.loco.legDebug(0).left,
                        d1 ? '_' : '^', dot(a1, right), dot(a1, fwd), a1.y, length(vel[1]), w.loco.legDebug(1).left,
                        feet, shins, knees, std::max(feet, std::max(shins, knees)) > 0.01f ? "<<<" : cross > 0 ? "x" : "");
        }
        for (int s = 0; s < 2; ++s) was[s] = ankle[s];
        Locomotion::Footstep f; while (w.loco.consumeFootstep(f)) {}
    }
    return o;
}

void check(const char* what, float v, float most, const std::string& where) {
    ++checks;
    const bool ok = v <= most;
    if (!ok) ++bad;
    std::printf("  %s  %-58s %8.3f  (at most %.3f)  %s\n", ok ? "ok  " : "FAIL", what, v, most, where.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    bool each = false; int series = -1, seriesHz = 60;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--scenes")) each = true;
        if (!std::strcmp(argv[i], "--series") && i + 2 < argc) { series = std::atoi(argv[i + 1]); seriesHz = std::atoi(argv[i + 2]); }
    }
    const Thickness th = thickness();
    const std::vector<Scene> all = scenes();
    if (series >= 0) {
        std::printf("%s at %d fps\n", all[(size_t)series].name.c_str(), seriesHz);
        run(all[(size_t)series], seriesHz, th, true);
        return 0;
    }
    std::printf("half widths: knee %.3f calf %.3f ankle %.3f shoe %.3f\n", th.knee, th.calf, th.ankle, th.shoe);
    static const char* const kinds[3] = { "straight ahead", "left and right, facing where he goes", "left and right, facing the camera" };
    if (each) std::printf("      %-36s fps   feet  shins  knees  cross  inair  m/s   jump   slide tangled hips steps/s\n", "");
    for (int kind = 0; kind < 3; ++kind) {
        Seen w; std::string at[9]; float share = 0, secs = 0;
        for (size_t k = 0; k < all.size(); ++k) {
            if (all[k].kind != kind) continue;
            for (int hz : { 30, 60, 144 }) {
                const Seen s = run(all[k], hz, th, false);
                if (each) std::printf("  %3d %-36s %3d %+6.3f %+6.3f %+6.3f %+6.3f %+6.3f %5.1f %5.1f %6.3f %5.1f%% %5.2f %5.1f\n", (int)k, all[k].name.c_str(), hz,
                                      s.feet, s.shins, s.knees, s.cross, s.crossAir, s.speed, s.jerk, s.stands, 100.0f * s.tangled / all[k].seconds, s.hips, (float)s.steps / all[k].seconds);
                char b[96];
                const auto take = [&](float& v, float x, int j, float when) {
                    if (x <= v) return;
                    v = x; std::snprintf(b, sizeof b, "%s, %d fps, %.2f s", all[k].name.c_str(), hz, when); at[j] = b; };
                take(w.feet, s.feet, 0, s.at[0]); take(w.shins, s.shins, 1, s.at[1]); take(w.knees, s.knees, 2, s.at[2]);
                take(w.cross, s.cross, 3, s.at[3]); take(w.speed, s.speed, 5, s.at[5]);
                take(w.stands, s.stands, 7, s.at[7]); take(w.hips, s.hips, 8, s.at[8]);
                take(w.jerk, s.jerk, 6, s.at[6]);
                share += s.tangled; secs += all[k].seconds;
            }
        }
        std::printf("\n[%s]\n", kinds[kind]);
        check("a foot is inside the other foot or ankle, m", w.feet, 0.015f, at[0]);
        check("a shin is inside the other one, m", w.shins, 0.015f, at[1]);
        check("a knee is inside the other one, m", w.knees, 0.020f, at[2]);
        check("both down, a foot across the other one, m", w.cross, 0.0f, at[3]);
        check("legs inside each other, share of the time, %", 100.0f * share / secs, 1.0f, "");
        // Straight ahead at a sprint it is 10.7 and 4.5.
        check("the fastest ankle, m/s", w.speed, 17.0f, at[5]);
        check("an ankle's speed jumps in one frame, m/s", w.jerk, 10.0f, at[6]);
        check("the hips rise or fall, m/s", w.hips, 2.2f, at[8]);
        check("a standing sole moves in one frame, m", w.stands, 0.004f, at[7]);
    }
    std::printf("\n%s (%d of %d)\n", bad ? "LEGS GET TANGLED" : "all good", bad, checks);
    return bad ? 1 : 0;
}
