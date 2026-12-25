// incidents_bot.h - somebody who goes through the incidents of the street in every way there is.
#pragma once
#include "../src/game/IncidentsStage.h"
#include "city_events_town.h"
#include "../src/world/Sidewalks.h"
#include <map>
#include <set>

namespace pm {

struct BotWay {
    float pace = 6.0f;                   // m/s
    int   skill = 1;                     // 0 never waits for the right moment, 1 always, 2 now and then
    float quits = 1e9f;                  // seconds after which he walks off
    bool  watches = false;               // stands by, and does nothing
    bool  passes = false;                // walks on at once
    float answers = 1.0f;                // of the questions he answers
    float extra = 0.0f;                  // how often he does something other than the first thing offered
    std::vector<std::string> say;        // option keys to prefer, in turn
    std::string go;                      // prefer a prompt with this in it
    int   idle = -1;                     // the stage from which on he only stands and looks
    int   leaves = -1;                   // ... and from which on he walks off
    bool  harsh = false;                 // drives like a madman
};
struct BotRun {
    std::string ending;
    float seconds = 0;
    bool  over = false, cleared = false;
    int   cash = 0, stars = 0, spoken = 0;
    float jump = 0, solid = 0, inside = 0;      // the worst leap in one step; body-seconds in a solid and all of them
    float stray = 0;                            // body-seconds on a roadway off the crossings
    std::string worst;
    double ms = 0, msWorst = 0; long steps = 0;
    size_t people = 0;
    std::vector<int> stages;
};

struct Bot {
    Incidents& in;
    IncidentGround& g;
    const EventGround* solids = nullptr;        // the large events' idea of what is solid: not the one the incidents walk by
    uint32_t rng;
    IncidentFeed f;
    std::vector<Vec3> way; size_t leg = 0; Vec3 goal; float again = 0;
    float think = 0, pressed = 0, t = 0; size_t said = 0;
    bool moving = false, harsh = false;
    std::set<std::string> heard; std::string told; bool second = false;

    Bot(Incidents& i, uint32_t seed) : in(i), g(i.ground()), rng(seed | 1u) {}
    float rnd() { return nykit::rnd(rng); }

    void toward(const Vec3& to, float near_, float pace, float dt) {
        const Vec3 at = f.player;
        moving = false;
        if (f.driving) {
            Vec3 d(to.x - at.x, 0, to.z - at.z);
            const float l = lengthXZ(d), want = std::min(pace < 3 ? 1.8f : 12.0f, (harsh ? 9.0f : .8f) * std::max(0.0f, l - near_)), v = moveTowards(lengthXZ(f.velocity), l < near_ ? 0 : std::max(want, .8f), (harsh ? 60 : 7) * dt);
            moving = v > .05f; if (l < .01f || !moving) { f.velocity = Vec3(); return; }
            f.velocity = d * (v / l); f.player += f.velocity * dt; f.carYaw = std::atan2(d.x, d.z);
            return;
        }
        if (lengthXZ(to - at) < near_) return;
        moving = true;
        again -= dt;
        if (way.empty() || leg >= way.size() || (lengthXZ(goal - to) > 1.0f && again <= 0)) {
            goal = to; again = .4f; leg = 0;
            if (lengthXZ(to - at) < 4 && g.line(at, to, .25f)) way.assign(1, to);
            else if (!g.path(at, to, way)) way.assign(1, to);
        }
        float left = pace * dt;
        const Vec3 was = at;
        while (left > 0 && leg < way.size()) {
            const Vec3 d(way[leg].x - f.player.x, 0, way[leg].z - f.player.z);
            const float l = lengthXZ(d);
            if (l > left) { f.player += d * (left / l); left = 0; } else { f.player = Vec3(way[leg].x, 0, way[leg].z); left -= l; ++leg; }
        }
        f.velocity = (f.player - was) / dt;
    }

    void act(const BotWay& w, float dt, bool& still) {
        const IncidentPlay* p = in.play();
        f.press = f.held = false; f.choice = -1;
        pressed -= dt;
        still = true;
        if (!p) return;
        const Vec3 home = p->place().at;
        harsh = w.harsh;
        if (w.passes || t > w.quits || (w.leaves >= 0 && p->stage() >= w.leaves)) { still = false; f.driving = false; toward(g.walk().nearestPavement(home + p->place().along * 170 + p->place().in * 90), 2, w.passes ? 3.0f : 5.0f, dt); return; }
        if (w.idle >= 0 && p->stage() >= w.idle && in.choices().empty()) { f.velocity = Vec3(); return; }
        if (w.watches) { if (p->info().wheels) return; still = false; toward(p->cast().empty() ? home : p->cast()[0].pos, 6, 5, dt); if (!moving) f.velocity = Vec3(); return; }
        // Questions.
        const std::vector<std::string>& c = in.choices();
        if (!c.empty()) {
            f.velocity = Vec3();
            think += dt;
            if (think > .5f && rnd() < w.answers) {
                think = 0;
                for (size_t k = said; k < w.say.size() && f.choice < 0; ++k) for (size_t i = 0; i < c.size(); ++i) if (w.say[k] == p->option((int)i)) { f.choice = (int)i; said = k + 1; break; }
                if (!w.say.empty() && w.say[0] == "ears") {          // who listens to the tapper can do it too
                    static const char* const step[4] = { "tick-a-tack", "shuffle-ball-stop", "slap, slap, turn", "heel, toe, heel" };
                    const size_t c0 = told.find(": "), c1 = told.find("then: ");
                    if (c1 != std::string::npos) for (int i = 0; i < 4; ++i) if (!told.compare(second ? c1 + 6 : c0 + 2, std::strlen(step[i]), step[i])) f.choice = i;
                    if (f.choice >= 0) second = !second;
                }
                if (f.choice < 0 && !w.say.empty()) for (size_t i = 0; i < c.size(); ++i) for (const std::string& s : w.say) if (s == p->option((int)i)) f.choice = (int)i;
                if (f.choice < 0) f.choice = (int)(rnd() * (float)c.size()) % (int)c.size();
            }
            return;
        }
        good_ = p->moment() > .5f ? good_ + dt : 0;
        think = 0;
        // Something to be done.
        const std::vector<IncidentTask>& all = in.tasks();
        const IncidentTask* best = nullptr; const IncidentTask* first = nullptr;
        std::vector<const IncidentTask*> hands;
        for (const IncidentTask& k : all) {
            if (k.kind == IncidentTask::Press || k.kind == IncidentTask::Hold) hands.push_back(&k);
            else if (!first) first = &k;
            if (!w.go.empty() && k.prompt.find(w.go) != std::string::npos) best = &k;
        }
        if (!hands.empty()) {
            if (pick < 0 || pickFor <= 0) { pick = rnd() < w.extra ? (int)(rnd() * 97) : 0; pickFor = 6; }
            pickFor -= dt;
            if (!best) best = hands[(size_t)pick % hands.size()];
            // A thing to be reached that is far away while there is a place to be: the place comes first.
            if (first && lengthXZ(best->at - f.player) > 30 && lengthXZ(first->at - f.player) < lengthXZ(best->at - f.player)) best = first;
        } else if (!best) best = first;
        if (!best) { f.velocity = Vec3(); if (!p->info().wheels && !p->engaged()) { still = false; toward(p->cast().empty() ? home : p->cast()[0].pos, 7, w.pace, dt); } return; }
        if (best->kind == IncidentTask::Drive && !f.driving) { f.driving = true; f.velocity = Vec3(); }
        if (best->kind != IncidentTask::Drive && f.driving && lengthXZ(f.velocity) < .5f) { f.driving = false; f.player = g.free(f.player) ? f.player : home; }
        still = false;
        const bool hand = best->kind == IncidentTask::Press || best->kind == IncidentTask::Hold;
        toward(best->at, best->kind == IncidentTask::Drive ? 5.0f : hand ? std::max(.5f, best->r * .6f) : .7f, w.pace, dt);
        if (!moving || (hand && lengthXZ(best->at - f.player) < best->r * .95f)) {
            if (!moving) f.velocity = Vec3();
            if (best->kind == IncidentTask::Hold) f.held = true;
            char offered[200] = ""; in.offer(offered, 200);
            const bool his = std::strstr(offered, best->prompt.substr(0, 9).c_str()) != nullptr;
            if (best->kind == IncidentTask::Press && !his && !w.go.empty()) toward(best->at, .25f, 1.5f, dt);
            if (best->kind == IncidentTask::Press && pressed <= 0 && (his || w.go.empty())) {
                const bool timed = best->prompt.find("now!") != std::string::npos || p->moment() < .5f;
                bool wait = timed && (p->moment() < .5f || good_ > .45f);
                if (w.skill == 0 && timed) wait = p->moment() > .5f;
                if (w.skill == 2 && timed && rnd() < .02f) wait = false;
                if (!wait) { f.press = true; pressed = timed ? .65f : .35f; }
            }
        }
    }
    static Vec3 home_(const IncidentPlay* p) { return p->place().at; }
    int pick = -1; float pickFor = 0, good_ = 0;

    BotRun play(int kind, const Vec3& around, const BotWay& w, float dt, float hour = 13, const IncidentDebt* owed = nullptr, float most = 420) {
        BotRun r;
        f = IncidentFeed(); f.hour = hour; f.day = 3; f.player = around; f.money = 200; f.seconds = 50;
        if (!in.begin(kind, around, 10, 140, owed)) { r.ending = "no place"; return r; }
        const IncidentPlay* p = in.play();
        // Twenty-odd metres off, on the pavement, as it is met in the game.
        Vec3 from = p->place().at - p->place().along * 22;
        g.settle(from, .3f, 6);
        f.player = Vec3(from.x, 0, from.z);
        f.driving = p->info().wheels;
        if (f.driving) f.player = p->place().road - nykit::heading(p->place().roadYaw) * 40;
        way.clear(); leg = 0; t = 0; said = 0; heard.clear();
        std::vector<Vec3> was; std::vector<bool> inCar; float endAt = -1;
        int stage = -1;
        for (; t < most; t += dt) {
            if (t > stopAt) break;
            bool still = true;
            act(w, dt, still);
            f.seconds += dt;
            f.aim = normalizeSafe(p->place().at - f.player, Vec3(0, 0, 1)); f.eye = f.player - f.aim * 3 + Vec3(0, 1.8f, 0);
            const bool ended = in.over();
            const double a = nowMs();
            in.update(f, dt);
            const double ms = nowMs() - a; r.ms += ms; r.msWorst = std::max(r.msWorst, ms); ++r.steps;
            r.cash += in.takeCash(); r.stars += in.takeStars();
            IncidentCall call; while (in.takeCall(call)) {}
            char b[256]; while (in.notice(b, 256)) {}
            p = in.play();
            if (!p) { r.over = r.cleared = true; r.ending = in.lastEnding(); break; }
            if (p->stage() != stage) { stage = p->stage(); r.stages.push_back(stage); }
            for (const IncidentLine& l : in.lines()) { if (heard.insert(l.text).second) ++r.spoken; if (!l.text.compare(0, 8, "Listen: ") && l.text != told) { told = l.text; second = false; } }
            if (in.over() && !ended) { r.over = true; r.ending = in.lastEnding(); r.seconds = t; endAt = t; }
            if (endAt >= 0 && t > endAt + 6) { r.cleared = true; break; }
            // The bodies: where they are, not where they are drawn.
            const std::vector<IncidentActor>& cast = p->cast();
            r.people = std::max(r.people, cast.size());
            was.resize(cast.size(), Vec3(1e9f, 0, 0)); inCar.resize(cast.size(), false);
            for (size_t i = 0; i < cast.size(); ++i) {
                const IncidentActor& c = cast[i];
                if (!c.here || c.aboard) { was[i] = Vec3(1e9f, 0, 0); continue; }
                if (!good(c.pos) || !std::isfinite(c.yaw)) { r.worst = c.name + " is nan"; r.jump = 1e9f; }
                if (was[i].x < 1e8f) { const float d = lengthXZ(c.pos - was[i]) - 8.0f * std::max(dt, 1 / 30.0f); if (d > r.jump) { r.jump = d; r.worst = c.name; } }
                was[i] = c.pos;
                if (c.beast == AnimalKind::Count && c.up <= 0) {
                    r.inside += dt;
                    if (!solids->free(c.pos, .12f)) { r.solid += dt; if (bad[std::string(p->info().key) + "/" + c.name]++ % 700 == 0) std::printf("    speed %.2f settle %.2f, the player %.2f off, free %d;", c.speed, c.settle, lengthXZ(c.pos - f.player), g.free(f.player, .12f)), std::printf("    %s stands badly at stage %d: %.2f %.2f  way %d trails %d leaving %d  own ground says %d; from the place %.2f along %.2f in (%.2f %.2f)\n", c.name.c_str(), p->stage(), c.pos.x, c.pos.z, (int)c.walking(), c.trails, c.leaving, g.free(c.pos, .12f), dot(c.pos - home_(p), p->place().along), dot(c.pos - home_(p), p->place().in), p->place().toWall, p->place().toKerb); }
                }
            }
        }
        if (!r.over) r.ending = "stuck at stage " + std::to_string(p ? p->stage() : -1);
        if (r.seconds == 0) r.seconds = t;
        return r;
    }
    float stopAt = 1e9f;                 // for a picture: the incident is left as it is then
    std::map<std::string, int> bad;
    static bool good(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
};

} // namespace pm
