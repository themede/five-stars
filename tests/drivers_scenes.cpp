// drivers_scenes.cpp - the same five minutes happen to each kind of driver, and it is written
// down in words what they made of it. To be read, not only passed.
//   drivers_scenes [scene 0..6, or -1: all] [kind 0..23, or -1: all]
#include "drivers_run.h"
#include <cstdarg>
#include <cstdlib>
using namespace pm;
namespace {
const char* const kScene[] = { "the player stands in the road", "the player waits at the kerb", "the player crawls ahead in a car", "the player bumps them from behind", "a shot thirty metres away",
    "the player pays / refuses / swaps", "the player cuts in" };
struct Teller {
    DriversRun r; uint32_t id = 0; std::string last; int act = -1; float t = 0; bool still = false; std::string story;
    float standFrom = -1, stopGap = 0; int honks = 0;
    void line(const char* f, ...) { char b[400]; va_list a; va_start(a, f); std::vsnprintf(b, sizeof b, f, a); va_end(a); char h[24]; std::snprintf(h, sizeof h, "   %5.1f  ", t); story += h; story += b; story += "\n"; }
    const TrafficCar* car() { for (int i = 0; i < r.traffic->count(); ++i) if (r.traffic->car(i).id == id) return &r.traffic->car(i); return nullptr; }
    void watch(float dt) {
        t += dt;
        const Driver* d = r.drivers.driver(id); const TrafficCar* c = car();
        if (!d || !c) return;
        if ((int)d->act != act) { if (act >= 0 || d->act != DriverAct::None) line("%s%s%s", d->act == DriverAct::None ? "drives on" : driverActName(d->act), d->act != DriverAct::None && !d->why.empty() ? ": " : "", d->act != DriverAct::None ? d->why.c_str() : ""); act = (int)d->act; }
        if (d->honks > honks) { line("honks, %.1f s", d->honk); } honks = d->honks;
        for (const DriverSpeech& s : r.drivers.speech()) if (s.id == id && s.text != last) { last = s.text; line("\"%s\"", s.text.c_str()); }
        const bool now = c->speed < 0.2f;
        if (now != still) { if (now) line("stands, %.1f m from him", lengthXZ(c->pos - r.feed.player) - c->halfLength); else line("moves"); still = now; }
    }
};
}
int main(int argc, char** argv) {
    const int only = argc > 1 ? std::atoi(argv[1]) : -1, who = argc > 2 ? std::atoi(argv[2]) : -1;
    for (int scene = 0; scene < 7; ++scene) {
        if (only >= 0 && scene != only) continue;
        std::printf("\n================ %s ================\n", kScene[scene]);
        for (int k = 0; k < kDriverKinds; ++k) {
            if (who >= 0 && k != who) continue;
            Teller w; DriversRun& r = w.r;
            r.walkers = false;
            r.begin(Vec3(-60, 0, 0), 5u, 15.0f, 0.0f, 60);
            r.drivers.bustle = 0.0f;
            const float dt = 1.0f / 30.0f;
            r.feed.player = Vec3(0, 0, 900); r.run(6.0f, dt);
            // Somebody with a free road ahead of him and time to see what is on it.
            const TrafficCar* c = nullptr; float best = 1e9f;
            for (int i = 0; i < r.traffic->count(); ++i) { const TrafficCar& o = r.traffic->car(i); if (o.inJunction || o.wrecked() || o.state != DriveState::Cruise || o.speed < 6.0f || r.net.fast(o.lane)) continue;
                const float left = r.net.laneLength(o.lane) - o.s; if (left < 62.0f || o.sees.gap < 60.0f || (r.net.lanesOn(o.lane.link, o.lane.dir) < 2) != (scene != 6)) continue;
                const float q = lengthXZ(o.pos - r.eye); if (q < best) { best = q; c = &o; } }
            if (!c) { std::printf("nobody comes\n"); continue; }
            w.id = c->id; r.drivers.recast(w.id, (DriverKind)k);
            const Vec3 f = c->forward(), right = c->right(), from = c->pos; const float hl = c->halfLength;
            Vec3 at = from + f * 34.0f, vel; const float ground = c->cgHeight;
            float his = 0.0f, along = 34.0f, side = 0.0f;
            int answer = k % 3; bool done = false;
            if (scene == 6) { along = 7.5f + hl; side = -3.2f; his = 9.0f; }
            for (int i = 0; i < (int)(34.0f / dt); ++i) {
                const TrafficCar* now = w.car(); if (!now) break;
                r.own.clear(); r.feed.afoot = r.feed.driving = false; r.feed.playerId = 7; r.feed.carId = 9; r.feed.playerFwd = f;
                TrafficObstacle o; o.pos = at;
                switch (scene) {
                case 0: r.feed.afoot = true; o.id = 7; o.radius = 0.35f; if (w.t > 24.0f) o.pos = at = from + f * 34.0f + right * 6.0f; r.own.push_back(o); break;
                case 1: at = from + f * 34.0f + right * (w.t < 7.0f ? 3.6f : std::max(3.6f - 1.4f * (w.t - 7.0f), -8.0f)); vel = w.t < 7.0f ? Vec3() : right * -1.4f; r.feed.afoot = true; r.feed.playerFwd = right * -1.0f; o.pos = at; o.vel = vel; o.id = 7; o.radius = 0.35f; r.own.push_back(o); break;
                case 2: case 6:
                    if (scene == 2) his = 2.2f; else { side = std::min(side + 3.2f * dt, 0.0f); if (w.t > 2.0f) his = std::max(his - 3.0f * dt, 3.0f); }
                    along += his * dt; if (along > 150.0f) his = 0.0f;
                    at = from + f * along + right * side; vel = f * his; r.feed.driving = true; o.pos = at; o.vel = vel; o.id = 9; o.vehicle = true; o.mass = 1400; o.fwd = f; o.halfLength = 2.2f; o.halfWidth = 0.9f; o.radius = 2.3f; r.own.push_back(o); break;
                case 3: case 5:
                    if (!done && w.t > 0.5f) { r.drivers.bump(w.id, now->pos - f * hl, 5.0f, false, false); done = true; w.line("a bump from behind"); at = now->pos - f * 8.0f - right * 2.6f; }
                    if (done) { r.feed.afoot = scene == 5; r.feed.driving = scene == 3; const Vec3 to = now->pos - f * (hl + 1.4f) - right * 2.0f; const Vec3 e = to - at; const float q = lengthXZ(e); vel = q > 0.4f ? e * (std::min(6.0f, 1.5f * q) / q) : Vec3(); at = at + vel * dt; }
                    break;
                case 4: r.feed.afoot = true; at = from + f * 30.0f + right * 5.0f; if (!done && w.t > 1.0f) { r.drivers.bang(at, 1.0f); done = true; w.line("a shot"); } break;
                default: break;
                }
                r.feed.player = at + Vec3(0, ground, 0); r.feed.playerVel = vel;
                if (scene == 5 && r.drivers.offer() && r.drivers.offer()->id == w.id) { const DriverOffer q = *r.drivers.offer(); if (w.t > 13.0f && answer >= 0) { w.line("[%s] -> %s", q.prompt.c_str(), q.choices[(size_t)answer].c_str()); r.drivers.choose(answer); answer = -1; } }
                r.step(dt); w.watch(dt);
                DriverEnding e; while (r.drivers.take(e)) if (e.id == w.id) w.line("ending: %s, %d dollars", e.deed == DriverDeed::Paid ? "paid" : e.deed == DriverDeed::Papers ? "papers swapped" : e.deed == DriverDeed::Refused ? "refused" : e.deed == DriverDeed::DroveOff ? "drove off" : e.deed == DriverDeed::CalledPolice ? "called the police" : e.deed == DriverDeed::Struck ? "struck" : "forgiven", e.dollars);
            }
            std::printf("\n-- %s\n%s", driverWays((DriverKind)k).name, w.story.c_str());
            if (k == 0 && scene == 0) std::printf("%s\n", r.drivers.about(w.id).c_str());
        }
    }
}
