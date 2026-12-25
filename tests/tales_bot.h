// tales_bot.h - somebody who lives through the tales for a test: walks the pavements,
// drives by the rules, takes the ferry, and does with the hands what the panel asks.
// `spoil` is a way of doing the step in hand wrong until it fails. See tales_play.cpp.
#pragma once
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
#include "../src/game/CityRides.h"
#include "../src/game/LaneRider.h"
#include "../src/game/Tales.h"
#include "../src/game/TrainRide.h"
#include "../src/world/NyHarbour.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace pm {
struct TalesCity {
    RoadNet net;
    NewYork city;
    NyDetail parts;
    CityMap map;
    CityFleet fleet;
    WalkNet walk;
    JobWorld jobs;
    StoryWorld story;
    void build() {
        NewYork::layRoads(net);
        city.build(net);
        buildNyParts(city, net, parts);
        city.addSolids(parts.solids);
        city.addLabels(parts.labels);
        city.addUnder(parts.cuts, parts.vaults);
        map.setRoads(&net);
        fleet.build(net, map, 1);
        jobs.build(net, map, city, &fleet);
        walk.build(net);
        story.build(jobs, walk, city, parts);
    }
};

enum class TaleSpoil : int { None = 0, Died, Late, Seen, Lost, Caught, Away, Left, Noticed, Film, Rough, Clumsy, Shout, Count };

struct TaleBot {
    TalesCity& c;
    Tales& s;
    TaleFeed f;
    double t = 1000.0;                            // of the timetables
    int    variant = 0;
    bool   quick = false;
    TaleSpoil spoil = TaleSpoil::None;
    int    tries = 0;                             // of a quarrel: which of the wrong ways
    int    money = 0;
    float  inStep = 0.0f;
    const TaleStep* on = nullptr;
    LaneRider car;
    CityRide  boat;
    bool   fromKings = false;

    TaleBot(TalesCity& c_, Tales& s_) : c(c_), s(s_) { f.dt = 0.05f; f.hour = 12.0f; f.pos = c.jobs.nearest(NewYork::spawn()).walk; }

    // ---- getting about ----
    Vec3   goal = Vec3(1e9f, 0, 0);
    std::vector<WalkStep> legs;
    size_t leg = 0;
    float  lift = 0.0f, pause = 0.0f, tapped = 0.0f, asked = 0.0f;
    std::vector<Vec3> trail;
    size_t behind = 0;
    TrainRide train;
    std::vector<Vec3> bus;

    void straight(const Vec3& to, float speed) {
        const Vec3 d(to.x - f.pos.x, 0, to.z - f.pos.z);
        const float len = lengthXZ(d), step = speed * f.dt;
        if (len < 1e-3f) { f.speed = 0.0f; return; }
        f.look = std::atan2(d.x, d.z);
        f.pos = len <= step ? Vec3(to.x, f.pos.y, to.z) : f.pos + d * (step / len);
        f.speed = std::min(speed, len / f.dt);
    }
    void walkTo(const Vec3& to, float speed) {
        f.speed = 0.0f;
        const float off = lengthXZ(to - f.pos);
        if (std::fabs(to.y - f.pos.y) > 0.7f) {
            const bool down = std::fabs(f.pos.y) > 0.7f && off > 0.5f;
            if (down || off < 0.5f) {             // a lift or a stair: it takes its time
                if ((lift += f.dt) > 12.0f) { f.pos.y = down ? 0.0f : to.y; lift = 0.0f; }
                return;
            }
        } else if (off < 14.0f || std::fabs(f.pos.y) > 0.7f) { f.pos.y = to.y; straight(to, speed); return; }
        if (lengthXZ(to - goal) > 0.5f) {
            goal = to;
            legs.clear();
            leg = 0;
            if (to.x < 735.0f && f.pos.x < 735.0f && std::fabs(f.pos.y) < 0.7f) c.walk.route(Vec3(f.pos.x, 0, f.pos.z), Vec3(to.x, 0, to.z), legs);
            legs.push_back({ to, -1 });
        }
        if (leg >= legs.size()) { goal.x = 1e9f; return; }
        const Vec3 p = legs[leg].pos;
        if (lengthXZ(p - f.pos) < 0.3f) ++leg; else straight(p, speed);
    }
    void sit() { if (f.travel == Travel::Car) return; car.cfg.hurry = 0.95f; car.place(c.net, c.jobs.nearest(f.pos).at); f.travel = Travel::Car; f.pos = car.pos(); goal.x = 1e9f; }
    void out() { if (f.travel != Travel::Car) return; f.travel = Travel::Foot; f.pos = c.jobs.nearest(f.pos).walk; f.speed = 0.0f; goal.x = 1e9f; }
    void driveTo(const Vec3& to, float hurry = 0.95f) {
        sit();
        if (lengthXZ(to - f.pos) < 2.5f && f.speed < 0.2f) { f.speed = 0.0f; return; }
        car.cfg.hurry = hurry;
        if (lengthXZ(to - goal) > 0.5f) { goal = to; car.go(c.map, to); }
        car.update(f.dt);
        f.pos = car.pos(); f.look = car.yaw(); f.speed = car.speed();
    }
    // Over the river, from the gate of whichever slip has a boat in it.
    static bool kings(const Vec3& p) { return p.x > 1000.0f; }
    void sail(bool home) {
        if (boat.aboard()) {
            f.pos = boat.where(t);
            f.speed = 0.0f;
            f.ferry = true;
            Vec3 p = f.pos;
            CityRide r = boat;
            // Up to the end from which one steps off, when she has made fast over there.
            const int which = boat.index;
            const nyplay::Landing l = nyplay::ferryLanding(t, which);
            if (l.in && l.home == fromKings) {
                r.local.z = l.home ? -24.0f : 24.0f;
                if (r.leave(t, p) && kings(p) != fromKings) { f.pos = p; boat = CityRide(); f.ferry = false; goal.x = 1e9f; }
            }
            return;
        }
        const float side = f.pos.z < 0.0f ? -1.0f : 1.0f;
        const Vec3 gate = home ? Vec3(nyharbour::kBankX + 3.0f, 0, side * nyharbour::kSlipZ) : Vec3(809.8f, nyharbour::kDeck, side * nyharbour::kSlipZ);
        if (lengthXZ(f.pos - gate) > 1.0f) { land(gate); return; }
        f.pos = gate;
        f.speed = 0.0f;
        CityRide r;
        if (CityRide::find(t, f.pos, r) && r.kind == CityRide::Kind::Ferry) { boat = r; fromKings = home; f.ferry = true; }
    }
    // By the shortest honest way, on this side of the river.
    void land(const Vec3& to, float speed = 3.0f) {
        if (!kings(to) && f.pos.x < 760.0f && lengthXZ(to - f.pos) > 450.0f && std::fabs(f.pos.y) < 0.7f) { driveTo(c.jobs.nearest(to).at); if (f.speed > 0.0f || lengthXZ(f.pos - c.jobs.nearest(to).at) > 9.0f) return; out(); }
        out();
        walkTo(to, speed);
    }
    void reach(const StoryPlace& p, float speed = 3.0f) {
        if (boat.aboard() || kings(p.stand) != kings(f.pos)) { out(); sail(kings(f.pos)); return; }
        if (f.travel == Travel::Car && lengthXZ(p.at - f.pos) > 9.0f) { driveTo(p.at); return; }
        out();
        if (!kings(f.pos) && f.pos.x < 760.0f && lengthXZ(p.stand - f.pos) > 450.0f && std::fabs(f.pos.y) < 0.7f) { driveTo(p.at); return; }
        walkTo(p.stand, speed);
    }
    void follow(const Vec3& him, float keep, float speed) {
        if (trail.empty() || lengthXZ(trail.back() - him) > 0.6f) trail.push_back(him);
        f.speed = 0.0f;
        if (lengthXZ(him - f.pos) < keep) { behind = trail.size() - 1; return; }
        float left = speed * f.dt;
        while (left > 0.0f && behind < trail.size()) {
            const float d = length(trail[behind] - f.pos);
            if (d <= left) { f.pos = trail[behind++]; left -= d; }
            else { f.pos = f.pos + (trail[behind] - f.pos) * (left / d); left = 0.0f; }
        }
        f.speed = speed;
    }
    void turn(float to) { const float d = std::remainder(to - f.look, TWO_PI); f.look += clampf(d, -3.0f * f.dt, 3.0f * f.dt); }

    void byRail(const TaleStep& st, const StoryPlace& to) {
        if (train.aboard()) {
            f.pos = train.where(t);
            f.speed = 12.0f;
            Vec3 p = f.pos;
            if (std::fabs(f.pos.z - to.stand.z) < 100.0f && std::fabs(s.world.place(st.from).stand.z - f.pos.z) > 160.0f && train.leave(t, p)) { f.travel = Travel::Foot; f.pos = p; train.train = -1; }
            return;
        }
        const StoryPlace& from = s.world.place(st.from);
        if (lengthXZ(f.pos - to.stand) < 110.0f && s.state().s.target.z == to.stand.z) { walkTo(to.stand, 3.0f); return; }
        if (lengthXZ(f.pos - from.stand) > 1.0f || std::fabs(f.pos.y - from.stand.y) > 0.5f) { reach(from); return; }
        f.speed = 0.0f;
        const float mid = from.stand.y < -1.0f ? nysub::kX : nyel::kX;
        for (float off = -8.0f; off <= 8.0f; off += 0.8f)
            for (float z = -20.0f; z <= 20.0f; z += 4.0f) {
                TrainRide r;
                if (!TrainRide::find(t, Vec3(mid + off, from.stand.y, from.stand.z + z), r)) continue;
                const Vec3 dir = r.under ? nysub::car(t, r.train, r.index).dir : nyel::car(t, r.train, r.index).dir;
                if (dir.z * (to.stand.z - from.stand.z) <= 0.0f) continue;
                train = r;
                f.travel = Travel::Train;
                f.pos = train.where(t);
                return;
            }
    }
    void byBus(const TaleStep& st, const StoryPlace& to) {
        if (f.travel == Travel::Bus) {
            if (bus.empty()) { f.travel = Travel::Foot; f.pos = c.jobs.nearest(f.pos).walk; return; }
            straight(bus.front(), 9.0f);
            if (lengthXZ(f.pos - bus.front()) < 0.5f) bus.erase(bus.begin());
            return;
        }
        const StoryPlace& from = s.world.place(st.from);
        if (lengthXZ(f.pos - to.stand) < 60.0f && s.state().s.target.z == to.stand.z) { walkTo(to.stand, 3.0f); return; }
        if (lengthXZ(f.pos - from.stand) > 1.0f) { reach(from); return; }
        for (const JobWorld::Line& l : c.jobs.lines()) {
            const int n = (int)l.stops.size();
            for (int i = 0; i < n; ++i) {
                if (lengthXZ(l.stops[(size_t)i].walk - from.stand) > 6.0f) continue;
                std::vector<Vec3> way;
                for (int k = 1; k < n; ++k) {
                    way.push_back(l.stops[(size_t)((i + k) % n)].at);
                    if (lengthXZ(l.stops[(size_t)((i + k) % n)].walk - to.stand) < 6.0f) { bus = way; f.travel = Travel::Bus; f.pos = l.stops[(size_t)i].at; return; }
                }
            }
        }
    }

    // ---- small work ----
    std::vector<int> tune;
    int  note = -1;
    size_t played = 0;
    bool was = false;
    void hands(const TaleStep& st) {
        const TaleHandView& h = s.state().hand;
        if (!h.on) { f.use = !s.state().s.prompt.empty(); tune.clear(); note = -1; played = 0; was = false; return; }
        tapped += f.dt;
        const bool bad = spoil == TaleSpoil::Clumsy;
        switch (h.kind) {
        case TaleHandKind::Echo:                  // heard, and given back: nothing is read out of the machine
            if (!h.mine) { if (was) { tune.clear(); played = 0; was = false; } if (h.lit >= 0 && note < 0) tune.push_back(h.lit); note = h.lit; break; }
            was = true;
            note = -1;
            if (tapped < 0.35f || played >= tune.size()) break;
            f.choice = bad ? (tune[played] + 1) % 3 : tune[played];
            ++played;
            tapped = 0.0f;
            break;
        case TaleHandKind::Valves: {
            if (tapped < 0.4f) break;
            int best = 99, first = -1;
            for (int n = 0; n < 125; ++n) {
                const int k[3] = { n % 5, n / 5 % 5, n / 25 };
                bool ok = true;
                for (int g = 0; g < 3; ++g) { int v = h.gauge[g]; for (int q = 0; q < 3; ++q) v += k[q] * TaleHands::turn(q, g); ok = ok && v % 5 == h.want[g]; }
                if (ok && k[0] + k[1] + k[2] < best) { best = k[0] + k[1] + k[2]; first = k[0] ? 0 : k[1] ? 1 : k[2] ? 2 : -1; }
            }
            f.choice = first;
            tapped = 0.0f;
            break;
        }
        case TaleHandKind::Lock:
            if (tapped < 0.25f) break;
            tapped = 0.0f;
            for (int i = 0; i < 3; ++i) if (h.gauge[i] != st.code[(size_t)i] - '0') { f.choice = i; return; }
            f.use = true;
            break;
        case TaleHandKind::Needle:                // the finger is a tenth of a second late, like anybody's
            if (tapped < 0.4f) break;
            if (bad ? h.needle < h.lo : h.needle > h.lo + 0.03f && h.needle < h.hi - 0.03f) { f.use = true; tapped = 0.0f; }
            break;
        default:
            if (!bad && tapped > 0.25f && h.needle < 0.5f * (h.lo + h.hi)) { f.use = true; tapped = 0.0f; }
        }
    }

    // ---- the step in hand ----
    JobSpot flee;
    bool began = false, fled = false;
    JobPace flight;
    float fled0 = 0.0f;
    std::vector<Vec3> nooks;
    bool there(const StoryPlace& p, float r = 0.5f) const { return lengthXZ(f.pos - p.stand) < r && std::fabs(f.pos.y - p.stand.y) < 0.5f; }

    void doing(const TaleStep& st) {
        const TaleWorld& w = s.world;
        const StoryPlace& p = w.place(st.place);
        const TaleState& m = s.state();
        const bool bad = spoil != TaleSpoil::None;
        const Vec3 him = m.props.empty() ? p.person : m.props[0].pos;
        if (spoil == TaleSpoil::Died) { f.health = 0.0f; return; }
        if (spoil == TaleSpoil::Late) { f.speed = 0.0f; if (st.act != TaleAct::Cab || inStep > 900.0f) return; }
        switch (st.act) {
        case TaleAct::Go: case TaleAct::Reach:
            if (st.ride == Travel::Train) byRail(st, p);
            else if (st.ride == Travel::Bus) byBus(st, p);
            else if (st.wheels || p.road || st.ride == Travel::Car) driveTo(p.at);
            else reach(p);
            break;
        case TaleAct::Talk: reach(p); f.use = !m.s.prompt.empty(); break;
        case TaleAct::Choose: break;
        case TaleAct::Carry:
            if (st.wheels) { driveTo(p.at, 0.9f); if (bad) { f.crashes = 1; f.crashHard = 7.0f; } }
            else if (bad) { out(); f.speed = 6.0f; }
            else reach(p);
            break;
        case TaleAct::Find:
            if (m.props.empty() || lengthXZ(f.pos - m.props[0].pos) > 25.0f || std::fabs(f.pos.y - m.props[0].pos.y) > 1.0f) reach(p);
            else { out(); walkTo(m.props[0].pos, 1.5f); f.use = !m.s.prompt.empty(); }
            break;
        case TaleAct::Photo: {
            if (!there(p)) { reach(p); break; }
            f.speed = 0.0f;
            const Vec3 v = p.look - (f.pos + Vec3(0, 1.65f, 0));
            f.look = std::atan2(v.x, v.z) + (bad ? 1.5f : 0.0f);
            f.pitch = std::atan2(v.y, lengthXZ(v));
            if (!jobHourIn(f.hour, st.hour0, st.hour1)) f.hour = st.hour0;
            f.use = (pause += f.dt) > 1.0f;
            if (f.use) pause = 0.0f;
            break;
        }
        case TaleAct::Wait:
            if (!there(p)) { reach(p); break; }
            f.speed = 0.0f;
            f.use = inStep > 5.0f;
            break;
        case TaleAct::Buy:
            if (!m.s.hasTarget) break;
            if (lengthXZ(f.pos - m.s.target) > 0.5f) {
                StoryPlace shop = p;
                shop.stand = m.s.target;
                shop.at = c.jobs.nearest(m.s.target).at;
                reach(shop);
                break;
            }
            f.speed = 0.0f;
            if ((pause += f.dt) > 1.0f) f.bought = st.item < 0 ? st.shop * 100 : st.item;
            break;
        case TaleAct::Follow: {
            const StoryPlace& from = w.place(st.from);
            const bool away = !m.props.empty() && m.s.detail.rfind("Come", 0) != 0 && m.s.detail.rfind("You need", 0) != 0;
            if (trail.empty() && !away && (lengthXZ(f.pos - from.stand) > (st.wheels ? 45.0f : 22.0f) || std::fabs(f.pos.y - from.stand.y) > 4.0f)) { if (st.wheels) driveTo(from.at); else reach(from); break; }
            if (st.wheels) sit(); else out();
            if (m.props.empty()) break;
            if (spoil == TaleSpoil::Lost && !trail.empty() && lengthXZ(him - trail[0]) > 1.0f) { f.speed = 0.0f; break; }
            const bool looking = m.s.detail.find("ooking") != std::string::npos || m.s.detail.find("slowing") != std::string::npos;
            if (looking && !bad) { if (trail.empty() || lengthXZ(trail.back() - him) > 0.6f) trail.push_back(him); f.speed = 0.0f; break; }
            follow(him, spoil == TaleSpoil::Seen ? 3.0f : st.wheels ? 28.0f : 14.0f, st.wheels ? 24.0f : 3.0f);
            break;
        }
        case TaleAct::Chase: {
            const StoryPlace& from = w.place(st.from);
            if (trail.empty() && lengthXZ(f.pos - from.person) > (st.wheels ? 40.0f : 18.0f)) { if (st.wheels) driveTo(from.at); else reach(from); break; }
            if (st.wheels) sit(); else out();
            if (m.props.empty()) break;
            if (trail.empty()) trail.push_back(him);
            if (bad && lengthXZ(him - trail[0]) > 1.0f) { f.speed = 0.0f; if (!st.wheels) f.pos = him + Vec3(90.0f, 0, 0); break; }       // looked the wrong way
            follow(him, st.wheels ? 9.0f : 0.5f, st.wheels ? 24.0f : 5.8f);
            break;
        }
        case TaleAct::Escape: {
            if (st.wheels) sit(); else if (f.travel == Travel::Car) out();
            if (bad) { f.speed = 0.0f; if (st.wheels && !m.props.empty()) f.pos = him + Vec3(3.0f, 0, 0); break; }        // stopped in front of him
            if (m.props.empty()) { fled = false; flight = JobPace(); f.speed = 0.0f; break; }
            if (!fled) {
                fled = true;
                float best = -1e9f;
                for (const JobSpot& q : c.jobs.spots()) {
                    const float d = lengthXZ(q.walk - f.pos), want = st.wheels ? 900.0f : 260.0f, score = lengthXZ(q.walk - him) - 2.0f * std::fabs(d - want);
                    if (score > best) { best = score; flee = q; }
                }
            }
            if (!st.wheels) { walkTo(flee.walk, 5.0f); break; }
            if (flight.p.empty()) { JobSpot a; a.at = f.pos; a.yaw = car.yaw(); flight = jobRoute(c.jobs, { a, flee }, 1.0f); fled0 = inStep; }
            f.speed = inStep - fled0 < flight.time() ? 14.0f : 0.0f;
            f.pos = flight.atTime(inStep - fled0, &f.look);
            break;
        }
        case TaleAct::Protect: {
            if (inStep < 200.0f && !began && !there(p)) { reach(p); break; }
            out();
            began = true;
            f.speed = 0.0f;
            if (bad) { if (lengthXZ(f.pos - p.person) < (spoil == TaleSpoil::Left ? 45.0f : 20.0f)) straight(p.person + Vec3(0, 0, 60), 5.0f); break; }
            const TaleProp* pest = nullptr;
            for (size_t i = 1; i < m.props.size(); ++i) {
                const TaleProp& q = m.props[i];
                const Vec3 to = him - q.pos;
                if (dot(Vec3(std::sin(q.yaw), 0, std::cos(q.yaw)), to) > 0.0f && (!pest || lengthXZ(to) < lengthXZ(him - pest->pos))) pest = &q;
            }
            const Vec3 to = pest ? pest->pos : p.stand;
            if (lengthXZ(to - f.pos) > (pest ? 1.6f : 0.4f)) straight(to, 3.5f);
            break;
        }
        case TaleAct::Listen:
            if (bad && !m.props.empty() && lengthXZ(f.pos - him) < 16.0f && std::fabs(f.pos.y - him.y) < 0.5f) { straight(him, 1.5f); break; }
            if (m.s.detail == "Stand still and listen") { f.speed = 0.0f; break; }
            reach(p);
            break;
        // ---- the tales' own ----
        case TaleAct::Call: f.speed = 0.0f; f.use = inStep > 1.0f && !m.s.prompt.empty(); break;
        case TaleAct::Round: {
            // To those that are left, in their order; a step away from one first, when it was the last.
            const TaleStop* next = nullptr;
            if (stops.empty() || stops.size() != went) { lastStop = f.pos; went = stops.size(); }
            for (const TaleStop& q : st.stops) {
                if (stops.count(&q) || (st.blind && next)) continue;
                if (!next || (!st.blind && lengthXZ(w.place(q.place).stand - lastStop) < lengthXZ(w.place(next->place).stand - lastStop))) next = &q;
            }
            if (!next) { stops.clear(); break; }
            const StoryPlace& q = w.place(next->place);
            reach(q, st.slack > 0.0f ? 4.5f : 3.0f);       // against the clock one trots
            if (there(q, 0.6f) && m.s.prompt == next->prompt) { f.use = true; stops.insert(next); }
            break;
        }
        case TaleAct::Calm: reach(p); f.use = there(p, 0.6f) && !m.s.prompt.empty(); break;
        case TaleAct::Hand:
            if (!there(p)) { reach(p); break; }
            f.speed = 0.0f;
            hands(st);
            break;
        case TaleAct::Play:
            if (!there(p)) { reach(p); break; }
            f.speed = 0.0f;
            if ((pause += f.dt) > 30.0f) { pause = 0.0f; ++f.played[(int)st.game]; ++f.won[(int)st.game]; }
            break;
        case TaleAct::Watch:
            if (!there(p)) { reach(p); break; }
            f.speed = 0.0f;
            if (m.s.detail != "Something moved" || m.props.empty()) break;
            turn(std::atan2(m.props.back().pos.x - f.pos.x, m.props.back().pos.z - f.pos.z) + (bad ? PI : 0.0f));
            break;
        case TaleAct::Hide: hide(st, p); break;
        case TaleAct::Sail: reach(p); break;
        case TaleAct::Cab: {
            const StoryPlace& from = w.place(st.from.empty() ? st.place : st.from);
            const bool in = m.s.detail.rfind("Pick up", 0) != 0 && m.s.detail.rfind("You need", 0) != 0 && !m.s.detail.empty();
            if (kings(f.pos)) { reach(from); break; }
            if (!in || spoil != TaleSpoil::Late) driveTo(in ? p.at : from.at, st.slack > 0.0f ? 0.9f : 0.75f); else f.speed = 0.0f;
            if (in && spoil == TaleSpoil::Rough) { f.crashes = 1; f.crashHard = 7.0f; }
            break;
        }
        default: break;
        }
    }
    std::set<const TaleStop*> stops;
    size_t went = 0;
    Vec3   lastStop;                               // where the last of them was: the nearest from there is next

    // Behind his back: the nearest nook that his eyes do not reach, by a way that is clear.
    void hide(const TaleStep&, const StoryPlace& p) {
        const TaleState& m = s.state();
        if (!began) { reach(p); began = there(p, 6.0f) && f.travel == Travel::Foot && !m.props.empty(); if (began) nooks.clear(); return; }
        f.speed = 0.0f;
        if (spoil != TaleSpoil::None) { if (!m.props.empty()) walkTo(m.props[0].pos, 2.0f); return; }
        if (m.props.empty()) return;
        const TaleWorld& w = s.world;
        if (nooks.empty())
            for (float x = -20.0f; x <= 20.0f; x += 1.0f) for (float z = -20.0f; z <= 20.0f; z += 1.0f) {
                const Vec3 q = p.stand + Vec3(x, 0, z);
                float y;
                if (x * x + z * z < 420.0f && w.stands(q, 0.3f, y) && std::fabs(y - p.stand.y) < 0.4f) nooks.push_back(Vec3(q.x, y, q.z));
            }
        const TaleProp& him = m.props[0];
        auto cost = [&](const Vec3& q) {
            const Vec3 d = q - him.pos;
            const float away = lengthXZ(d), side = std::fabs(std::remainder(std::atan2(d.x, d.z) - him.yaw, TWO_PI));
            const bool seen = (away < 11.0f && side < 1.15f) || away < 2.4f;
            return (seen ? 50.0f : 0.0f) + 2.0f * std::max(0.0f, 1.9f - side) + std::fabs(away - 7.0f) * 0.25f;
        };
        const Vec3* best = nullptr;
        float least = cost(f.pos) - 0.8f;
        for (const Vec3& q : nooks) {
            const float d = lengthXZ(q - f.pos);
            if (d > 7.0f || cost(q) + 0.3f * d >= least) continue;
            bool clear = true;
            for (float k = 0.5f; k < d && clear; k += 0.5f) { float y; clear = w.stands(f.pos + (q - f.pos) * (k / d), 0.28f, y) && std::fabs(y - f.pos.y) < 0.4f; }
            if (clear) { least = cost(q) + 0.3f * d; best = &q; }
        }
        if (best) straight(*best, 2.6f);
    }

    void frame() {
        f.use = f.next = f.skip = f.giveUp = f.arrested = false;
        f.choice = f.bought = -1;
        f.crashes = 0;
        f.health = 100.0f;
        f.clockRate = 1.0f / 40.0f;
        const TaleState& m = s.state();
        const TaleMission* mission = s.mission();
        const TaleStep* st = mission ? &mission->steps[(size_t)s.book().step] : nullptr;
        const TaleStep* now = m.s.phase == StoryPhase::Doing ? st : nullptr;
        if (now && now != on) { on = now; inStep = 0.0f; trail.clear(); behind = 0; pause = 0.0f; began = false; fled = false; flight = JobPace(); goal.x = 1e9f; stops.clear(); lastStop = f.pos; went = 0; }
        inStep += f.dt;
        if (boat.aboard()) f.pos = boat.where(t);
        switch (m.s.phase) {
        case StoryPhase::Doing: if (st) doing(*st); break;
        case StoryPhase::Saying: f.speed = 0.0f; f.next = quick; break;
        case StoryPhase::Asking: {
            f.speed = 0.0f;
            if ((asked += f.dt) < 0.3f) break;
            asked = 0.0f;
            const int n = (int)m.s.options.size();
            if (st->act == TaleAct::Calm) {
                // Every round has one of each; which one it is shows only in the words.
                int round = -1, pick[3] = { -1, -1, -1 };
                for (int r = 0; r < (int)st->rounds.size(); ++r) if (st->rounds[(size_t)r].options[0].label == m.s.options[0] || st->rounds[(size_t)r].options[1].label == m.s.options[0] || st->rounds[(size_t)r].options[2].label == m.s.options[0]) round = r;
                for (int i = 0; i < n; ++i) for (const TaleOption& o : st->rounds[(size_t)round].options) if (o.label == m.s.options[(size_t)i]) pick[o.worth + 1] = i;
                const int want = spoil != TaleSpoil::Shout ? 1 : tries == 0 ? -1 : tries == 1 ? 0 : round < 2 ? 1 : -1;
                f.choice = pick[want + 1];
            } else f.choice = variant % n;
            break;
        }
        default: f.speed = 0.0f;
        }
    }
    void tick() {
        s.update(f);
        t += f.dt;
        c.net.updateSignals(f.dt);
        f.hour = std::fmod(f.hour + f.dt * f.clockRate, 24.0f);
        const float ask = s.takeHour();
        if (ask >= 0.0f) f.hour = ask;
        money += s.takeMoney();
    }
};
} // namespace pm
