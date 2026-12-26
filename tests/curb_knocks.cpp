// A parked car that is driven into: it leaves its place, takes its share of the blow, spins,
// comes to rest, and the street goes on past it.  Links the game's objects; no window.
#include <cmath>
#include <cstdio>
#include "../src/game/CurbKnocks.h"
#include "../src/game/StreetFleet.h"
#include "../src/world/NewYork.h"
using namespace pm;
static int bad = 0, seen = 0;
#define CHECK(c, ...) do { ++seen; if (!(c)) { ++bad; std::printf("FAIL %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

int main() {
    streetFleet("assets");
    RoadNet net; NewYork city; NewYork::layRoads(net); net.finish(); city.build(net);
    CurbCars curb; curb.survey(city, net);
    Traffic traffic; traffic.init(&net, 7); traffic.cfg.maxCars = 0;
    std::vector<TrafficObstacle> obs(1); traffic.setObstacles(&obs);
    CurbFeed feed; feed.day = 3; feed.hour = 12.5f; feed.eye = Vec3(339, 2, 560); feed.look = Vec3(1, 0, 0); feed.player = feed.eye;
    std::vector<CurbSight> road; feed.road = &road;
    curb.update(feed, 1.0f / 60);
    auto nearest = [&]() { int at = -1; float best = 1e9f; for (int i = 0; i < (int)curb.places().size(); ++i) { const float d = length(curb.places()[(size_t)i].at - feed.eye); if (d < best && curb.carAt(i).here) { best = d; at = i; } } return at; };

    // Past them, with a hand's breadth between: nobody stirs.
    const int first = nearest();
    CHECK(first >= 0, "no parked car");
    CurbPose p = curb.pose(first, curb.carAt(first));
    const Vec3 f(std::sin(p.yaw), 0, std::cos(p.yaw)), r(f.z, 0, -f.x);
    const NyCarInfo& n = nyCarInfo(p.model);
    MovingHull me; me.half = Vec3(.95f, .6f, 2.3f); me.mass = 1600; me.rot = Quat::rotY(p.yaw);
    me.vel = f * 14; me.center = p.pos - r * (.5f * n.wide + me.half.x + .25f) + Vec3(0, .6f, 0);
    CHECK(curbKnocks(curb, traffic, me) == 0, "one goes that was only passed");
    // Leaning on the wall at a crawl does nothing.
    me.rot = Quat::rotY(p.yaw + PI * .5f); me.center = p.pos - r * (.5f * n.wide + me.half.z + .05f) + Vec3(0, .6f, 0); me.vel = r * .3f;
    CHECK(curbKnocks(curb, traffic, me) == 0, "one goes at a crawl");

    // Into its rear corner at fifty.
    const float speed = 14;
    me.vel = r * speed; me.center = p.pos - r * (.5f * n.wide + me.half.z + .8f) - f * (.5f * n.len - .4f) + Vec3(0, .6f, 0);
    const int hit = curbKnocks(curb, traffic, me);
    CHECK(hit >= 1 && traffic.count() == hit, "%d let go, %d bodies", hit, traffic.count());
    CHECK(!curb.carAt(first).here, "it is still in its place");
    curb.update(feed, 1.0f / 60);
    int alarms = 0; for (const CurbEvent& e : curb.events()) alarms += e.kind == CurbEventKind::Metal;
    CHECK(alarms >= 1, "nobody heard it");
    int me_ = -1; for (int i = 0; i < traffic.count(); ++i) if (length(traffic.car(i).pos - p.pos) < 1.2f) me_ = i;
    CHECK(me_ >= 0, "the body is not where the car stood");
    if (me_ < 0) return 1;
    const uint32_t id = traffic.car(me_).id;
    const TrafficCar was = traffic.car(me_);
    CHECK(was.stray && was.wrecked() && was.model == (int)p.model && std::fabs(was.yaw - p.yaw) < 1e-4f && was.mass > 600, "not the same car");
    Vec3 at = me.center, v = me.vel; float lost = 0, spin = 0;
    for (int k = 0; k < 600; ++k) {
        const float dt = 1.0f / 60;
        at += v * dt;
        TrafficObstacle& o = obs[0];
        o.pos = at; o.vel = v; o.radius = 1; o.halfLength = me.half.z; o.halfWidth = me.half.x; o.fwd = r; o.mass = me.mass; o.vehicle = true; o.id = 9000;
        traffic.update(dt, feed.eye, Vec3(1, 0, 0));
        for (const TrafficImpact& im : traffic.impacts()) if (im.obstacleId == 9000) {
            const Vec3 j = im.normal * (-(im.soft && !im.shared ? me.mass : im.mass) * im.speed);
            v += j / me.mass; lost += length(j) / me.mass; at += im.normal * -im.depth;
        }
        v = v * std::max(1 - 5 * dt / std::max(length(v), .1f), 0.0f);
        for (int i = 0; i < traffic.count(); ++i) if (traffic.car(i).id == id) spin = std::max(spin, std::fabs(traffic.car(i).yawRate));
        curb.update(feed, dt);
    }
    const TrafficCar* now = nullptr; for (int i = 0; i < traffic.count(); ++i) if (traffic.car(i).id == id) now = &traffic.car(i);
    CHECK(now, "it is gone");
    if (now) {
        const float went = lengthXZ(now->pos - was.pos);
        std::printf("hit at %.0f m/s: it went %.2f m, turned %.0f degrees, %.1f rad/s at most, damage %.2f; the other lost %.1f m/s\n", speed, went, std::fabs(wrapPi(now->yaw - was.yaw)) * RAD2DEG, spin, now->damage, lost);
        CHECK(went > .8f && went < 9, "it went %.2f m", went);
        CHECK(spin > .4f, "it did not turn");
        CHECK(lengthXZ(now->vel) < .05f && std::fabs(now->yawRate) < .05f, "it has not come to rest");
        CHECK(now->damage > .1f && now->blinker == 0 && now->brakeLight == 0, "damage %.2f, lamps %.1f %.1f", now->damage, now->blinker, now->brakeLight);
        CHECK(lost > 2 && lost < speed, "the other lost %.1f m/s", lost);
    }
    CHECK(!curb.carAt(first).here, "another stands in its place already");
    std::printf("%d checks, %d failed\n", seen, bad);
    return bad ? 1 : 0;
}
