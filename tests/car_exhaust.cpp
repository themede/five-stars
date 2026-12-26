// What comes out of the pipes: where they are, and what an engine makes of the cold, the
// pedal and the limiter. Links the game's objects; no window.
#include <cmath>
#include <cstdio>
#include "../src/game/CarExhaust.h"
#include "../src/render/Renderer.h"
#include "../src/vehicle/Chassis.h"
using namespace pm;
static int bad = 0, seen = 0;
#define CHECK(c, ...) do { ++seen; if (!(c)) { ++bad; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Look { size_t most = 0; float dark = 1, alpha = 0; int fires = 0, lights = 0; float back = 0; };

static ExhaustEngine idle(CarKind k) {
    ExhaustEngine e;
    e.id = 1; e.kind = k; e.cg = .5f; e.pos = Vec3(0, .5f, 0); e.revs = .03f;
    return e;
}

// `drive` gives the engine second by second.
template <class F> static Look run(CarKind k, const ExhaustAir& air, float seconds, float dt, F drive) {
    CarExhaust ex;
    ex.setRoot("assets");
    ExhaustEngine e = idle(k);
    Look o;
    for (float t = 0; t < seconds; t += dt) {
        drive(e, t);
        e.pos += e.vel * dt;
        ex.begin(e.pos + Vec3(0, 1, -6), air);
        ex.feed(e);
        ex.end(dt);
        o.most = std::max(o.most, ex.count());
        PunctualLight l[4];
        o.lights = std::max(o.lights, ex.lights(l, 4));
        float a = 0;
        for (const CarExhaust::Puff& p : ex.puffs()) {
            CHECK(std::isfinite(p.pos.x + p.pos.y + p.pos.z + p.vel.x + p.vel.y + p.vel.z) && p.alpha >= 0 && p.alpha <= 1, "%s: a puff out of its mind", carName(k));
            CHECK(length(p.pos - e.pos) < 8 + length(e.vel) * p.life + 12 * p.life, "%s: a puff %.1f m away", carName(k), length(p.pos - e.pos));
            if (p.fire) ++o.fires; else { o.dark = std::min(o.dark, p.col.y); a += p.alpha * (1 - p.age / p.life); }
        }
        o.alpha = std::max(o.alpha, a);
    }
    return o;
}

int main() {
    const ExhaustAir warm{ Vec3(1, 0, 0), 24, 0 }, frost{ Vec3(1, 0, 0), -6, 0 };
    int electric = 0;
    for (int i = 0; i < (int)CarKind::Count; ++i) {
        const CarKind k = (CarKind)i;
        const ExhaustKit& kit = exhaustKit(k, "assets");
        const ChassisSpec c = carChassis(k);
        if (kit.electric) {
            ++electric;
            const Look o = run(k, frost, 2, 1.0f / 60, [](ExhaustEngine& e, float) { e.throttle = 1; e.revs = .7f; ++e.pops; });
            CHECK(o.most == 0 && o.lights == 0, "%s smokes", carName(k));
            continue;
        }
        CHECK(!kit.pipes.empty(), "%s has no pipe", carName(k));
        for (const ExhaustPipe& p : kit.pipes) {
            CHECK(std::fabs(p.at.x) < c.bodyWidth * .5f + .12f && p.at.y > .08f && p.at.y < 1.4f && std::fabs(p.at.z) < c.bodyLength * .5f + .45f, "%s: a pipe at %.2f %.2f %.2f", carName(k), p.at.x, p.at.y, p.at.z);
            CHECK(std::fabs(length(p.dir) - 1) < .001f && p.dir.z < .3f && p.r > .01f && p.r < .09f, "%s: a pipe blows %.2f %.2f %.2f through %.3f", carName(k), p.dir.x, p.dir.y, p.dir.z, p.r);
        }
        auto still = [](ExhaustEngine&, float) {};
        const Look summer = run(k, warm, 4, 1.0f / 60, still), winter = run(k, frost, 4, 1.0f / 60, still);
        CHECK(winter.alpha > 2.5f * summer.alpha, "%s: no more in the frost, %.2f against %.2f", carName(k), winter.alpha, summer.alpha);
        CHECK(summer.most > 4 && winter.most < 120, "%s: %zu puffs in summer, %zu in winter", carName(k), summer.most, winter.most);
        const Look bang = run(k, warm, 1, 1.0f / 60, [](ExhaustEngine& e, float t) { e.revs = .9f; e.throttle = t < .5f ? 1.0f : 0; if (t > .52f && e.pops < 3) ++e.pops; });
        CHECK(kit.diesel ? bang.fires == 0 : bang.fires > 0 && bang.lights == 1, "%s: %d flames, %d lights after three bangs", carName(k), bang.fires, bang.lights);
        const Look tip = run(k, warm, 1.2f, 1.0f / 60, [](ExhaustEngine& e, float t) { e.throttle = t < .3f ? 0.0f : 1.0f; e.revs = .2f + .3f * t; e.load = e.throttle; e.boost = saturate(t - .5f); e.vel = Vec3(0, 0, 4 * t); });
        if (kit.diesel) CHECK(tip.dark < .25f && tip.alpha > 3 * summer.alpha, "%s: no soot (%.2f, %.2f)", carName(k), tip.dark, tip.alpha);
        // Fifteen frames a second and a hundred kilometres an hour.
        const Look slow = run(k, frost, 3, 1.0f / 15, [](ExhaustEngine& e, float t) { e.vel = Vec3(0, 0, 28); e.throttle = std::fmod(t, 1.0f) < .5f ? 1.0f : 0; e.revs = .8f; e.pops += e.throttle == 0; });
        CHECK(slow.most <= CarExhaust::kMost, "%s: %zu puffs", carName(k), slow.most);
        // Switched off: it clears. Started: a puff.
        CarExhaust ex; ex.setRoot("assets");
        ExhaustEngine e = idle(k);
        for (int f = 0; f < 600; ++f) { e.firing = false; ex.begin(Vec3(0, 1, -5), warm); ex.feed(e); ex.end(1.0f / 60); }
        CHECK(ex.count() == 0, "%s smokes with the key out", carName(k));
        for (int f = 0; f < 30; ++f) { e.firing = true; ex.begin(Vec3(0, 1, -5), warm); ex.feed(e); ex.end(1.0f / 60); }
        const size_t started = ex.count();
        CHECK(started > 6, "%s starts without a puff: %zu", carName(k), started);
    }
    CHECK(electric == 3, "%d electric cars", electric);
    // A whole street of them, and those far off cost nothing.
    CarExhaust ex; ex.setRoot("assets");
    for (int f = 0; f < 240; ++f) {
        ex.begin(Vec3(0, 1, 0), frost);
        for (int i = 0; i < 80; ++i) { ExhaustEngine e = idle((CarKind)(i % (int)CarKind::Count)); e.id = 100 + i; e.pos = Vec3((float)(i % 4) * 3, .5f, (float)(i / 4) * 6 - 20); e.throttle = .5f; e.revs = .4f; ex.feed(e); }
        ex.end(1.0f / 60);
        CHECK(ex.count() <= CarExhaust::kMost, "%zu puffs in the street", ex.count());
    }
    std::printf("a street of 80 in the frost: %zu puffs\n", ex.count());
    for (int f = 0; f < 300; ++f) { ExhaustEngine e = idle(CarKind::Van); e.pos = Vec3(0, 0, 200); ex.begin(Vec3(0, 1, 0), frost); ex.feed(e); ex.end(1.0f / 60); }
    CHECK(ex.count() == 0, "%zu puffs from a car nobody sees", ex.count());
    std::printf("%d checks, %d failed\n", seen, bad);
    return bad ? 1 : 0;
}
