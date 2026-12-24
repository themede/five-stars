// =============================================================================
//  camera_foot.cpp - moving on foot as the player gets it: keys and mouse in,
//  the runner and the picture out.
//
//  The real controller and the real camera, in the order main.cpp runs them,
//  at 30, 60 and 144 fps and with uneven frames. No window and no renderer:
//  what is measured is where he goes, how long it takes, where he stands in
//  the frame and what the lens is inside of.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\camera_foot.cpp ^
//       src\render\Camera.cpp src\game\Character.cpp src\game\Physique.cpp ^
//       src\anim\Locomotion.cpp src\anim\Skeleton.cpp ^
//       /Fobuild\tobj\ /Fe:build\camera_foot.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>
#include "../src/anim/Locomotion.h"
#include "../src/render/Camera.h"
// Without this header the test drives the rule main.cpp had before it, so the
// same file shows what was wrong when it is put beside the old sources.
#if __has_include("../src/input/FootInput.h")
#include "../src/input/FootInput.h"
#include "../src/input/Keys.h"
#define PM_FOOT_INPUT 1
#else
#define PM_FOOT_INPUT 0
#endif

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got, const char* unit = "") {
    std::printf("  %s  %-62s %8.3f %s\n", ok ? "ok  " : "FAIL", what, got, unit);
    if (!ok) ++g_fail;
}

struct Held { bool w = false, a = false, s = false, d = false, shift = false, ctrl = false, aim = false, crouch = false; };

struct Box { Vec3 mn, mx; };
struct World {
    std::vector<Box> boxes;
    // As TestWorld::trace answers: metres along the ray, and nothing at all
    // for a box the ray starts inside of.
    static bool trace(void* user, const Vec3& a, const Vec3& b, float& t) {
        const World& w = *static_cast<const World*>(user);
        const Vec3 d = b - a;
        const float len = length(d);
        if (len < 1e-6f) return false;
        const float o[3] = { a.x, a.y, a.z }, v[3] = { d.x / len, d.y / len, d.z / len };
        float best = len;
        bool hit = false;
        for (const Box& x : w.boxes) {
            const float mn[3] = { x.mn.x, x.mn.y, x.mn.z }, mx[3] = { x.mx.x, x.mx.y, x.mx.z };
            float t0 = 0, t1 = best;
            bool miss = false;
            for (int i = 0; i < 3 && !miss; ++i) {
                if (std::fabs(v[i]) < 1e-9f) { miss = o[i] < mn[i] || o[i] > mx[i]; continue; }
                float p = (mn[i] - o[i]) / v[i], q = (mx[i] - o[i]) / v[i];
                if (p > q) std::swap(p, q);
                t0 = std::max(t0, p); t1 = std::min(t1, q);
                miss = t0 > t1;
            }
            if (!miss && t0 > 0.0f && t0 < best) { best = t0; hit = true; }
        }
        t = best;
        return hit;
    }
#if PM_FOOT_INPUT
    static bool sweep(void* user, const Vec3& a, const Vec3& b, float r, float& t) {
        bool hit = false;
        for (const Box& x : static_cast<const World*>(user)->boxes)
            hit |= ThirdPersonCamera::sweepBox(a, b, x.mn, x.mx, r, false, t);
        return hit;
    }
#endif
    bool inside(const Vec3& p) const {
        for (const Box& b : boxes)
            if (p.x > b.mn.x && p.x < b.mx.x && p.y > b.mn.y && p.y < b.mx.y && p.z > b.mn.z && p.z < b.mx.z) return true;
        return false;
    }
    void push(Character& c, float r) const {
        for (const Box& b : boxes) {
            if (b.mn.y > 1.2f || b.mx.y < 0.35f) continue;
            const Vec3 p = c.state().pos;
            const Vec3 q(clampf(p.x, b.mn.x, b.mx.x), 0, clampf(p.z, b.mn.z, b.mx.z));
            const Vec3 d(p.x - q.x, 0, p.z - q.z);
            const float l = lengthXZ(d);
            if (l < r && l > 1e-5f) c.pushOut(d * ((r - l) / l), d * (1.0f / l));
        }
    }
};

struct Clock {
    int fps;                          // 0 = uneven: 7..34 ms, the way a loaded machine does it
    unsigned seed = 7;
    float next() {
        if (fps > 0) return 1.0f / (float)fps;
        seed = seed * 1103515245u + 12345u;
        return 0.007f + 0.027f * (float)((seed >> 16) & 0x7fff) / 32767.0f;
    }
};

struct Player {
    Character body;
    ThirdPersonCamera cam;
    World world;
    Clock clock;
    float t = 0, dt = 0;
    Vec3 dir;
    float ads = 0;
    bool still = false;               // no walk bob, to see the springs alone
#if PM_FOOT_INPUT
    FootInput feet;
#endif
    explicit Player(int fps, float yaw = 0) : clock{ fps } {
        Physique p;
        body.init(Vec3(), yaw);
        body.applyPhysique(p);
        cam.init(body.state());
        cam.setCollider(&World::trace, &world);
#if PM_FOOT_INPUT
        cam.setSweep(&World::sweep, &world);
        cam.onFoot = true;
#endif
    }
    void frame(const Held& k, float mdx = 0, float mdy = 0) {
        dt = clock.next();
        t += dt;
        cam.bobScale = still ? 0.0f : 1.0f;
        int gait = 1;
#if PM_FOOT_INPUT
        FootKeys fk;
        fk.forward = k.w; fk.back = k.s; fk.left = k.a; fk.right = k.d;
        cam.look(mdx, mdy);
        const Vec3 local = feet.update(fk, lengthXZ(body.state().velocity), dt);
        dir = footToWorld(local, cam.yaw());
        cam.setSteer(local);
#else
        const Vec3 f = normalizeSafe(Vec3(cam.forward().x, 0, cam.forward().z), Vec3(0, 0, 1));
        const Vec3 r = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0));
        dir = Vec3();
        if (k.w) dir += f;
        if (k.s) dir -= f;
        if (k.d) dir += r;
        if (k.a) dir -= r;
#endif
        if (k.shift) gait = 2;
        if (k.ctrl) gait = 0;
        if (k.aim) gait = std::min(gait, 1);
        ads = moveTowards(ads, k.aim ? 1.0f : 0.0f, dt / 0.25f);
        body.setAimLock(k.aim, cam.yaw());
        body.setCrouch(k.crouch);
        body.update(dir, gait, dt);
        world.push(body, 0.28f);
        cam.setAim(ads, 1.25f);
        cam.floorHeight = 0.30f;
        cam.focusHeight = 1.34f - .355f * body.state().crouch;
#if PM_FOOT_INPUT
        cam.update(body.state(), 0, 0, 0, dt);
#else
        cam.update(body.state(), mdx, mdy, 0, dt);
#endif
    }
    void run(const Held& k, float seconds, const std::function<void()>& each = {}) {
        const float end = t + seconds;
        while (t < end - 1e-4f) { frame(k); if (each) each(); }
    }
    float heading() const { const Vec3 v = body.state().velocity; return std::atan2(v.x, v.z); }
    // Where a point of the body is in the picture: -1..1 across a 16:9 frame.
    Vec3 onScreen(const Vec3& p) const {
        const Vec3 d = p - cam.position();
        const float z = std::max(dot(d, cam.forward()), 0.05f);
        const float h = std::tan(cam.fov() * 0.5f);
        return Vec3(dot(d, cam.right()) / (z * h * 16.0f / 9.0f), dot(d, cam.up()) / (z * h), z);
    }
    Vec3 chest() const { return body.state().pos + Vec3(0, 1.2f, 0); }
};

static const int kRates[] = { 30, 60, 144, 0 };
static const char* rateName(int r) { return r == 30 ? "30 fps" : r == 60 ? "60 fps" : r == 144 ? "144 fps" : "uneven"; }

static Held key(const char* s) {
    Held k;
    for (; *s; ++s) switch (*s) {
        case 'w': k.w = true; break; case 'a': k.a = true; break;
        case 's': k.s = true; break; case 'd': k.d = true; break;
        case '^': k.shift = true; break; case 'c': k.ctrl = true; break;
        case '*': k.aim = true; break; case '_': k.crouch = true; break;
    }
    return k;
}

// ------------------------------------------------------------- held keys ----
// Four seconds of one key and a mouse nobody touches. He was asked for one
// direction; how far round has he gone?
static void heldKeys(int fps) {
    std::printf("\n[a held key is a direction, %s]\n", rateName(fps));
    const char* set[] = { "w", "wa", "a", "sd", "s", "^s", "^wd", "^a" };
    for (const char* s : set) {
        Player p(fps);
        p.run(key(s), 1.0f);
        const float h0 = p.heading(), c0 = p.cam.yaw();
        float turned = 0, last = h0, camTurned = 0, lastCam = c0, fastest = 0;
        p.run(key(s), 4.0f, [&] {
            turned += wrapPi(p.heading() - last); last = p.heading();
            const float dc = wrapPi(p.cam.yaw() - lastCam);
            camTurned += dc; lastCam = p.cam.yaw();
            fastest = std::max(fastest, std::fabs(dc) / p.dt);
        });
        char what[96];
        std::snprintf(what, sizeof what, "%-4s 4 s: his course bends (camera %.0f, at most %.0f deg/s)", s,
                      camTurned * RAD2DEG, fastest * RAD2DEG);
        check(std::fabs(turned) * RAD2DEG < 60.0f, what, turned * RAD2DEG, "deg");
    }
}

// ----------------------------------------------------------- key to motion --
static void delays(int fps) {
    std::printf("\n[from the key to the motion, %s]\n", rateName(fps));
    for (const char* s : { "w", "^w", "a" }) {
        Player p(fps);
        p.run(Held(), 0.5f);
        const float t0 = p.t;
        float at = -1, half = -1;
        p.run(key(s), 1.5f, [&] {
            if (at < 0 && p.body.state().speed > 0.10f) at = p.t - t0;
            if (half < 0 && p.body.state().speed > 1.65f) half = p.t - t0;
        });
        char what[96];
        std::snprintf(what, sizeof what, "%-3s from rest: 0.1 m/s, then half a jog at %.0f ms", s, half * 1000);
        check(at < 0.12f || s[0] == 'a', what, at * 1000, "ms");
    }
    // Letting go.
    for (const char* s : { "w", "^w" }) {
        Player p(fps);
        p.run(key(s), 2.0f);
        const Vec3 at = p.body.state().pos;
        const float t0 = p.t;
        float stop = -1;
        p.run(Held(), 2.5f, [&] { if (stop < 0 && p.body.state().speed < 0.10f) stop = p.t - t0; });
        char what[96];
        std::snprintf(what, sizeof what, "%-3s let go: stands after %.0f ms, metres more", s, stop * 1000);
        check(true, what, lengthXZ(p.body.state().pos - at), "m");
    }
}

// ------------------------------------------------------------ swapping keys -
static void swaps(int fps) {
    std::printf("\n[one key for another, %s]\n", rateName(fps));
    // The finger leaves the first key `gap` before the second goes down (or
    // `-gap` after it). Speed lost against swapping on the very same frame.
    auto lost = [&](const char* from, const char* both, const char* to, float gap, int& idle) {
        auto lowest = [&](float g, int* none) {
            Player p(fps);
            p.run(key(from), 2.0f);
            if (std::fabs(g) > 0) p.run(key(both), std::fabs(g), [&] {
                if (none && lengthXZ(p.dir) < 0.05f) ++*none; });
            float sum = 0;
            p.run(key(to), 0.6f, [&] { sum += p.body.state().speed * p.dt; });
            return sum / 0.6f;
        };
        idle = 0;
        const float clean = lowest(0, nullptr);
        return (clean - lowest(gap, &idle)) / clean;
    };
    struct Case { const char *name, *from, *both, *to; } cases[] = {
        { "A, nothing, D at a jog",          "a", "", "d" },
        { "A, both, D at a jog",             "a", "ad", "d" },
        { "WA, W+both, WD at a sprint",      "^wa", "^wad", "^wd" },
        { "W, nothing, A at a sprint",       "^w", "^", "^a" },
        { "W, both, S at a jog",             "w", "ws", "s" },
    };
    for (const Case& c : cases) {
        int idle = 0;
        const float l = lost(c.from, c.both, c.to, 0.05f, idle);
        char what[96];
        std::snprintf(what, sizeof what, "%-28s 50 ms: %d frames of no order, pace lost", c.name, idle);
        check(idle == 0, what, 100 * l, "%");
    }
    // Two fingers never leave two keys together.
    Player p(fps);
    p.run(key("wa"), 0.65f);
    const float before = p.body.state().yaw;
    p.run(key("w"), 0.05f);
    p.run(Held(), 1.0f);
    check(true, "WA, W for 50 ms, let go: the stop turns him", wrapPi(p.body.state().yaw - before) * RAD2DEG, "deg");
}

// ------------------------------------------------------------------ mouse ---
static void mouse(int fps) {
    std::printf("\n[the mouse, %s]\n", rateName(fps));
    Player p(fps);
    p.run(key("^w"), 2.0f);
    const float want = 60.0f * DEG2RAD;
    p.frame(key("^w"), want / p.cam.sensitivity, 0);
    const float now = std::atan2(p.dir.x, p.dir.z);
    check(std::fabs(wrapPi(now - p.cam.yaw())) * RAD2DEG < 1.0f,
          "a flick: the order is behind the picture the same frame by", wrapPi(p.cam.yaw() - now) * RAD2DEG, "deg");
    float side = 0;
    p.run(key("^w"), 1.2f, [&] { side = std::max(side, std::fabs(p.onScreen(p.chest()).x)); });
    check(side < 0.20f, "60 deg flick at a sprint: he leaves the middle by", side, "of half a frame");
    // Aim while the view turns: the shoulders are after the camera.
    Player q(fps);
    q.run(key("*w"), 1.0f);
    float behind = 0;
    const float t0 = q.t;
    while (q.t < t0 + 1.0f) {
        q.frame(key("*w"), 1.5f * (q.dt > 0 ? q.dt : 1.0f / 60) / q.cam.sensitivity, 0);
        behind = std::max(behind, std::fabs(wrapPi(q.cam.yaw() - q.body.state().yaw)));
    }
    check(true, "aiming, the view turning at 86 deg/s: shoulders behind by", behind * RAD2DEG, "deg");
}

// --------------------------------------------------------------- the frame --
struct Shake { float side = 0, up = 0, jerk = 0, low = 9, high = -9; };
static Shake follow(Player& p, const std::function<Held(float)>& keys, float seconds) {
    Shake s;
    Vec3 l1, l2;
    int n = 0;
    const float t0 = p.t;
    while (p.t < t0 + seconds) {
        p.frame(keys(p.t - t0));
        const Vec3 q = p.onScreen(p.chest());
        s.side = std::max(s.side, std::fabs(q.x));
        s.low = std::min(s.low, q.y); s.high = std::max(s.high, q.y);
        if (++n > 2 && p.clock.fps > 0) {
            const Vec3 a = q - l1 * 2.0f + l2;
            s.jerk = std::max(s.jerk, std::sqrt(a.x * a.x + a.y * a.y) / (p.dt * p.dt));
        }
        l2 = l1; l1 = q;
    }
    s.up = s.high - s.low;
    return s;
}

static void inFrame(int fps) {
    std::printf("\n[where he stands in the picture, %s]\n", rateName(fps));
    struct Case { const char* name; const char *a, *b; float limit; } cases[] = {
        { "jog, a corner W to A",       "w",  "a",  0.22f },
        { "sprint, a corner W to A",    "^w", "^a", 0.22f },
        { "sprint, W to S",             "^w", "^s", 0.22f },
        { "sprint, A to D",             "^a", "^d", 0.25f },
        { "sprint, let go",             "^w", "",   0.10f },
    };
    for (const Case& c : cases) {
        Player p(fps);
        p.run(key(c.a), 0.7f);
        const Shake s = follow(p, [&](float t) { return t < 0.6f ? key(c.a) : key(c.b); }, 1.6f);
        char what[96];
        std::snprintf(what, sizeof what, "%-24s up and down %.3f, jerk %.0f, aside", c.name, s.up, s.jerk);
        check(s.side < c.limit, what, s.side, "of half a frame");
    }
    Player p(fps);
    p.run(key("^w"), 3.0f);
    const Shake s = follow(p, [](float) { return key("^w"); }, 2.0f);
    check(s.side < 0.03f && s.up < 0.02f, "steady sprint: he swings in the frame by", s.side + s.up, "of half a frame");
}

// A hop, a stair, a crouch, the sights up and down: what the lens does with it.
static void upAndDown(int fps) {
    std::printf("\n[up, down and aiming, %s]\n", rateName(fps));
    char what[96];
    auto ride = [&](const char* name, const Held& k, const std::function<float(float)>& height, float limit) {
        Player p(fps);
        p.still = true;
        p.run(k, 1.5f);
        const float t0 = p.t;
        float lo = 9, hi = -9, fastest = 0, y = p.cam.position().y;
        while (p.t < t0 + 1.6f) {
            p.body.setGroundHeight(height(p.t - t0));
            p.frame(k);
            const float q = p.onScreen(p.chest()).y;
            lo = std::min(lo, q); hi = std::max(hi, q);
            fastest = std::max(fastest, std::fabs(p.cam.position().y - y) / p.dt);
            y = p.cam.position().y;
        }
        std::snprintf(what, sizeof what, "%-26s the lens at most %.1f m/s, he moves", name, fastest);
        check(hi - lo < limit, what, hi - lo, "of half a frame");
    };
    ride("a hop at a jog", key("w"), [](float t) { return std::max(0.0f, 3.0f * t - 4.905f * t * t); }, 0.30f);
    ride("stairs at a jog", key("w"), [](float t) { return 0.17f * std::floor(t * 3.3f / 0.30f * 0.6f); }, 0.35f);
    for (const char* s : { "_", "*" }) {
        Player p(fps);
        p.still = true;
        p.run(key(""), 0.5f);
        float most = 0, worst = 0;
        Vec3 at = p.cam.position(), v;
        for (int half = 0; half < 2; ++half) p.run(key(half ? "" : s), 0.9f, [&] {
            const Vec3 now = (p.cam.position() - at) * (1.0f / p.dt);
            most = std::max(most, length(now));
            worst = std::max(worst, length(now - v));
            v = now; at = p.cam.position();
        });
        std::snprintf(what, sizeof what, "%s down and up: a frame changes its speed by %.1f, at most", s[0] == '_' ? "crouch" : "sights", worst);
        check(most < 16.0f, what, most, "m/s");
    }
}

// ------------------------------------------------------------------ walls ---
static void walls(int fps) {
    std::printf("\n[walls, %s]\n", rateName(fps));
    auto wall = [](float x0, float y0, float z0, float x1, float y1, float z1) { return Box{ Vec3(x0, y0, z0), Vec3(x1, y1, z1) }; };
    // How near a corner of the near plane comes to a wall: inside = seen through.
    auto through = [](const Player& p) {
        const float n = clampf(p.cam.armLength() * 0.08f, 0.045f, 0.12f);
        const float h = n * std::tan(p.cam.fov() * 0.5f), w = h * 16.0f / 9.0f;
        const Vec3 c = p.cam.position() + p.cam.forward() * n;
        for (int i = 0; i < 4; ++i)
            if (p.world.inside(c + p.cam.right() * (i & 1 ? w : -w) + p.cam.up() * (i & 2 ? h : -h))) return true;
        return p.world.inside(p.cam.position());
    };
    // Inside of him: the head and the trunk as one upright post.
    auto within = [](const Player& p) {
        const Vec3 d = p.cam.position() - p.body.state().pos;
        return d.y > 0.1f && d.y < 1.80f && lengthXZ(d) < 0.17f;
    };
    // Is there a wall between the lens and his chest?
    auto hidden = [](Player& p) { float t; return World::trace(&p.world, p.cam.position(), p.chest(), t); };

    struct Tally { int bad = 0, blind = 0, in = 0, n = 0; float leap = 0; };
    auto judge = [&](Player& p, const std::function<Held(float)>& k, const std::function<float(float)>& turn, float seconds) {
        Tally r;
        const float t0 = p.t;
        float arm = p.cam.armLength();
        while (p.t < t0 + seconds) {
            const float at = p.t - t0;
            p.frame(k(at), turn(at) * p.dt / p.cam.sensitivity, 0);
            r.bad += through(p); r.blind += hidden(p); r.in += within(p); ++r.n;
            r.leap = std::max(r.leap, std::fabs(p.cam.armLength() - arm));
            arm = p.cam.armLength();
        }
        return r;
    };
    auto still = [](float) { return 0.0f; };
    char what[96];
    auto say = [&](const char* name, const Tally& r) {
        std::snprintf(what, sizeof what, "%-29s /%d hidden %d, in him %d, leap %.2f m, in a wall", name, r.n, r.blind, r.in, r.leap);
        check(r.bad == 0 && r.blind == 0 && r.in == 0 && r.leap < 1.4f, what, r.bad, "frames");
    };
    {   // Sprint into a wall, then look along it and back at himself.
        Player p(fps);
        p.world.boxes.push_back(wall(-10, 0, 8, 10, 4, 9));
        say("sprint into a wall, turn round", judge(p, [](float) { return key("^w"); },
            [](float t) { return t > 2.0f ? 2.0f : 0.0f; }, 5.0f));
    }
    {   // Back into a wall.
        Player p(fps);
        p.world.boxes.push_back(wall(-10, 0, -4, 10, 4, -3));
        const Tally r = judge(p, [](float) { return key("s"); }, still, 3.0f);
        say("backing into a wall", r);
    }
    {   // A run along a wall, the view swinging into it and away.
        Player p(fps);
        p.world.boxes.push_back(wall(0.35f, 0, -10, 1.3f, 4, 60));
        say("along a wall, looking about", judge(p, [](float) { return key("w"); },
            [](float t) { return 1.6f * std::sin(t * 2.2f); }, 8.0f));
    }
    {   // An alley a metre wide.
        Player p(fps);
        p.world.boxes.push_back(wall(0.5f, 0, -10, 1.3f, 4, 60));
        p.world.boxes.push_back(wall(-1.3f, 0, -10, -0.5f, 4, 60));
        say("an alley a metre wide", judge(p, [](float) { return key("w"); },
            [](float t) { return 1.6f * std::sin(t * 2.2f); }, 8.0f));
    }
    {   // Aiming with the right shoulder on the wall: the lens moves 42 cm across.
        Player p(fps);
        p.world.boxes.push_back(wall(0.35f, 0, -10, 1.3f, 4, 60));
        say("aiming, a wall at the shoulder", judge(p, [](float t) { return t < 2 ? key("*") : key("*w"); }, still, 4.0f));
    }
    {   // Round the corner of a house: the boom has to come in, how hard?
        Player p(fps);
        p.world.boxes.push_back(wall(-9, 0, -4, -1.0f, 6, 1.0f));
        const Tally r = judge(p, [](float t) { return t < 0.5f ? key("w") : key("a"); }, [](float) { return 0.0f; }, 2.6f);
        say("round the corner of a house", r);
    }
    {   // A lamp post crossing the boom.
        Player p(fps);
        p.world.boxes.push_back(wall(-1.6f, 0, -2.0f, -1.5f, 4, -1.9f));
        p.run(key(""), 0.5f);
        float leap = 0, arm = p.cam.armLength();
        p.run(key("a"), 1.6f, [&] {
            leap = std::max(leap, std::fabs(p.cam.armLength() - arm));
            arm = p.cam.armLength();
        });
        check(leap < 0.60f, "a post crosses the boom: the lens leaps in one frame by", leap, "m");
    }
}

// -------------------------------------------------------- the same at any fps
static void rates() {
    std::printf("\n[one course at every frame rate]\n");
    Vec3 pos[4], lens[4];
    float arm[4], fov[4];
    for (int i = 0; i < 4; ++i) {
        Player p(kRates[i]);
        p.still = true;
        p.run(key("^w"), 2.0f);
        p.run(key("^d"), 1.0f - (p.t - 2.0f));
        p.run(key("wd"), 4.0f - p.t);
        pos[i] = p.body.state().pos; lens[i] = p.cam.position() - pos[i];
        arm[i] = p.cam.armLength(); fov[i] = p.cam.fov();
        std::printf("        %-8s he %.2f %.2f  lens %.2f %.2f %.2f  arm %.2f  lens angle %.3f\n", rateName(kRates[i]),
                    pos[i].x, pos[i].z, lens[i].x, lens[i].y, lens[i].z, arm[i], fov[i]);
    }
    float worst = 0;
    for (int i = 0; i < 3; ++i) worst = std::max(worst, length(lens[i] - lens[1]));
    check(worst < 0.12f, "the lens beside him differs from the one at 60 fps by", worst, "m");
}

// ---------------------------------------------------------- the walk on it --
static void hips(int fps) {
    std::printf("\n[the hips in the picture, %s]\n", rateName(fps));
    for (const char* s : { "cw", "w", "^w" }) for (int bob = 0; bob < 2; ++bob) {
        Player p(fps);
        HumanRig rig; rig.build();
        Pose pose; pose.init(rig.skel);
        Locomotion loco; loco.init(&rig); loco.reset(p.body.state());
        p.still = !bob;
        float lo = 9, hi = -9, wlo = 9, whi = -9, slo = 9, shi = -9;
        const float end = 4.0f;
        while (p.t < end) {
            p.frame(key(s));
            loco.update(p.body.state(), p.dt, pose);
            if (p.t < 2.0f) continue;
            const Vec3 h = pose.worldPos[rig.pelvis];
            const Vec3 q = p.onScreen(h);
            lo = std::min(lo, q.y); hi = std::max(hi, q.y);
            slo = std::min(slo, q.x); shi = std::max(shi, q.x);
            wlo = std::min(wlo, h.y); whi = std::max(whi, h.y);
        }
        char what[96];
        std::snprintf(what, sizeof what, "%-3s bob %s: hips %.1f cm up, on screen %.3f aside and up", s, bob ? "on " : "off",
                      (whi - wlo) * 100, shi - slo);
        check(true, what, hi - lo, "of half a frame");
    }
}

#if PM_FOOT_INPUT
static void taps() {
    std::printf("\n[a tap shorter than a frame]\n");
    Keys k;
    k.press(32); k.release(32);
    check(k.pressed(32) && k.down(32), "down and up between two frames is still a press", 1);
    k.nextFrame();
    check(!k.pressed(32) && !k.down(32), "and is gone on the next one", 1);
    k.press(65); k.nextFrame(); k.press(65);
    check(k.down(65) && !k.pressed(65), "the keyboard's own repeat is not a second press", 1);
    k.release(65); k.press(65);
    check(k.pressed(65), "let go and pressed again within a frame is one", 1);
    k.clear();
    check(!k.down(65), "a lost window lets everything go", 1);
}
#endif

// The car's camera, a number for its whole path: the same before and after.
static void car() {
    std::printf("\n[the car's camera]\n");
    ThirdPersonCamera cam;
    World w;
    w.boxes.push_back(Box{ Vec3(6, 0, 20), Vec3(9, 5, 60) });
    CharacterState cs;
    cs.maxSpeed = 40.0f;
    cam.init(cs);
    cam.setCollider(&World::trace, &w);
    cam.minDistance = 3.2f; cam.maxDistance = 14.0f; cam.focusHeight = 1.55f; cam.bobScale = 0.0f;
    cam.setArmLength(7.5f);
    double sum = 0;
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 900; ++i) {
        const float t = i * dt;
        cs.yaw = 0.7f * std::sin(t * 0.8f);
        cs.speed = 20.0f * saturate(t / 4.0f); cs.speedNorm = cs.speed / 40.0f;
        cs.velocity = Vec3(std::sin(cs.yaw), 0, std::cos(cs.yaw)) * cs.speed;
        cs.pos += cs.velocity * dt;
        cam.update(cs, i % 300 < 40 ? 6.0f : 0.0f, i % 300 < 20 ? 2.0f : 0.0f, 0, dt);
        const Vec3 p = cam.position() - cs.pos, f = cam.forward();
        sum += (p.x + 2 * p.y + 3 * p.z + 5 * f.x + 7 * f.y + 11 * f.z + 13 * cam.fov()) * (1 + i % 7);
    }
    check(std::fabs(sum - 37455.897) < 0.02, "its whole path summed up is what it was", sum);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    for (int r : kRates) {
        std::printf("\n================ %s ================\n", rateName(r));
        heldKeys(r); delays(r); swaps(r); mouse(r); inFrame(r); upAndDown(r); walls(r);
    }
#if PM_FOOT_INPUT
    taps();
#endif
    car();
    rates();
    hips(60);
    std::printf("\n%s (%d failed)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}
