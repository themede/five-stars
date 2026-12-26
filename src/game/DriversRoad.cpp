// DriversRoad.cpp - drivers among drivers: looking past the car in front, leaving a gap
// for somebody, saying thank you, one horn at a green and four behind a van, and what
// one does when something comes from behind with a siren. See Drivers.h.
#include "Drivers.h"
#include "DriversWords.h"
#include "../world/LandHeight.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
const char* const kAsleep = "the light is green and nobody moves";
bool sameRoad(const DriverCar& a, const DriverCar& b) { return a.link == b.link && a.dir == b.dir; }
}

void Drivers::among(Driver& d, const DriverCar& c, float dt) {
    const std::vector<DriverCar>& all = m_f.cars;
    const DriverCar* ahead = c.sees.ahead >= 0 && c.sees.ahead < (int)all.size() ? &all[(size_t)c.sees.ahead] : nullptr;

    // ---- the car before the car in front ----
    // Whoever looks only at the bumper ahead brakes when it brakes. The calm ones look further,
    // lift their foot early and need no brake at all; the queue behind them never gets the jerk.
    if (ahead && !c.inJunction) {
        float v2 = 1e9f, far_ = c.sees.gap + 2.0f * ahead->halfLength;
        const DriverCar* o = ahead;
        for (int k = 0; k < 3 && o->sees.ahead >= 0 && o->sees.ahead < (int)all.size() && o->sees.gap < 40.0f; ++k) {
            far_ += o->sees.gap;
            o = &all[(size_t)o->sees.ahead];
            if (o->speed < v2 && far_ < 70.0f) { v2 = o->speed; const float safe = std::sqrt(v2 * v2 + 2.0f * (1.6f + 1.6f * d.pushy) * std::max(far_ - 4.0f, 0.0f));
                if (d.pushy < 0.75f) d.will.cap = std::min(d.will.cap, std::max(safe, 1.5f)); }
            far_ += 2.0f * o->halfLength;
        }
        // The column moves: a foot is already on the pedal when the bumper ahead goes.
        if (c.speed < 0.3f && o != ahead && o->speed > 1.0f && ahead->speed < 0.5f && d.pushy > 0.3f) d.will.late = 0.0f;
    }
    // A light that has been red for a while is about to change, and the regulars know which.
    if (d.kind == DriverKind::Commuter || d.kind == DriverKind::Cabbie || d.kind == DriverKind::Chauffeur) d.will.late = 0.0f;

    // ---- a road that ends in a jam is left where it can still be left ----
    if (m_net && !c.inJunction && !c.fast && c.left > 34.0f && c.left < 105.0f && ahead && d.held > d.patience * 1.5f && d.will.turn == -2 && (d.pushy > 0.55f || d.held > 25.0f)
        && d.kind != DriverKind::Learner && d.kind != DriverKind::Tourist) {
        d.will.turn = c.turn == 0 ? (d.seed & 1u ? 1 : -1) : 0;
        d.why = "this street does not move, the next one may";
    }

    if (!c.inJunction && free(d) && !c.changing) letIn(d, c);
    // Held for somebody long enough, or they are in.
    if (d.act == DriverAct::LetIn) {
        const DriverCar* o = carOf(d.other);
        const bool in = o && o->link == c.link && o->dir == c.dir && (o->lane == c.lane || o->changing) && o->s > c.s;
        if (!o || !sameRoad(*o, c) || (in && d.since > 0.4f) || o->s < c.s + 1.0f || c.left < 12.0f) { d.honkRest = std::max(d.honkRest, 2.0f); d.chance = std::max(d.chance, 8.0f);
            // In: the flashers twice, or a hand up in the rear window.
            const auto k = in ? m_all.find(o->id) : m_all.end();
            if (k != m_all.end()) {
                Driver& t = k->second;
                if (free(t) && t.roll() < driverWays(t.kind).thanks) { begin(t, DriverAct::Thank, 1.5f, "somebody has let them in", d.id); ++counts.thanks; say(t, (int)DriverOn::Thanks, DriverTone::Kind, 12.0f, 16.0f); d.cheer = std::min(d.cheer + 0.15f, 1.0f); d.heat *= 0.8f; }
            }
            end(d);
        }
        else {
            const float gap = o->s - c.s - o->halfLength - c.halfLength;
            d.will.ghost = std::max(gap - 1.5f, 0.0f);
            d.will.ghostSpeed = std::max(o->speed - 0.6f, 0.0f);
        }
    }
    if (c.changing) d.leftOn = false;

    sirens(d, c);
    impatience(d, c, dt);

    // ---- an open road ----
    if (free(d) && d.close && d.flow > 0.75f && d.cheer > 0.6f && c.speed > 5.0f && d.roll() < 0.02f * dt * 60.0f * 0.16f) say(d, (int)DriverOn::Sing, DriverTone::Mutter, 30.0f, 12.0f);
}

// Somebody in the next lane has to come over, because a van stands in theirs. One car lets one
// car in: that is the zip, and nobody has to be a saint for it. Kind ones let in two.
void Drivers::letIn(Driver& d, const DriverCar& c) {
    if (c.fast || c.lanes < 2 || c.speed > 0.95f * c.limit || c.left < 22.0f || d.chance > 1e8f) return;
    for (int side = -1; side <= 1; side += 2) {
        const int lane = c.lane + side;
        if (lane < 0 || lane >= c.lanes) continue;
        const auto i = m_lanes.find(laneKey(c.link, c.dir, lane));
        if (i == m_lanes.end()) continue;
        for (int n : i->second.cars) {
            const DriverCar& o = m_f.cars[(size_t)n];
            const float on = o.s - c.s;
            if (on < 2.5f) break;
            if (on > 26.0f || !o.sees.wantsOver || o.sees.overTo != c.lane || o.wrecked) continue;
            // Nobody does it for one who could go by themselves, nor twice for the same one.
            if (o.id == d.other) return;
            const DriverCar* between = c.sees.ahead >= 0 ? &m_f.cars[(size_t)c.sees.ahead] : nullptr;
            if (between && sameRoad(*between, c) && between->lane == c.lane && between->s < o.s - 1.0f && between->s > c.s) return;       // it is the next one's to do
            const float room = on - o.halfLength - c.halfLength;
            if (room < 0.45f * c.speed) return;                  // too late to do it without a jerk for those behind
            const Driver* who = driver(o.id);
            const bool blocked = o.sees.wall < 20.0f || (who && who->held > 1.5f);
            const float want = d.courtesy + (blocked ? 0.30f : 0.0f) - 0.35f * d.heat;
            if (unit01(d.seed ^ o.id * 7919u) > want) return;
            begin(d, DriverAct::LetIn, 5.0f, blocked ? "the other lane is shut, and it is one for one" : "somebody would like to come over", o.id);
            d.flash = 0.45f;
            ++counts.letIn;
            say(d, (int)DriverOn::LetIn, DriverTone::Kind, 14.0f, 14.0f);
            return;
        }
    }
}

// The car makes way by itself (CityService::yield). What the driver does with it is another matter.
void Drivers::sirens(Driver& d, const DriverCar& c) {
    for (const DriverSiren& s : m_f.sirens) {
        const Vec3 rel = c.pos - s.pos;
        const float away = lengthXZ(rel), v = lengthXZ(s.vel);
        if (away > 80.0f || std::fabs(Land::over(c.pos) - Land::over(s.pos)) > 4.0f) continue;
        const Vec3 f = v > 1.0f ? s.vel * (1.0f / v) : c.fwd;
        const float on = dot(rel, f);
        if (dot(f, c.fwd) < 0.7f || std::fabs(rel.x * f.z - rel.z * f.x) > 9.0f) continue;
        if (on > 0.0f) {
            if (m_f.seconds - d.siren > 25.0) {
                d.siren = m_f.seconds; ++counts.yields;
                d.why = "something with a siren is behind";
                if (d.nerve < 0.3f) d.fright = std::min(d.fright + 0.25f, 1.0f);
                if (d.roll() < 0.3f) say(d, (int)DriverOn::Siren, DriverTone::Plain, 15.0f, 16.0f);
            }
            // Some are slow to see it: they look for where it comes from first.
            const float slow = d.kind == DriverKind::OnPhone || d.kind == DriverKind::Music || d.kind == DriverKind::Sleepy ? 28.0f : 65.0f;
            if (on < slow && !c.inJunction && c.left > 12.0f) {          // near the line: over it, and out of the way
                d.will.foot = 1.3f; d.will.late = 0.0f; d.will.stay = true; d.will.side = 0;             // aside and slower: CityService::yield sees to it
                 if (d.act == DriverAct::Search || d.act == DriverAct::Gawp) end(d); }
        } else if (on > -26.0f && d.pushy > 0.8f && d.nerve > 0.5f && m_f.seconds - d.siren < 25.0) {
            // And some have waited all day for a clear road with a fire engine in front of it.
            d.will.pace *= 1.15f; d.will.gap = std::max(d.will.gap, 1.2f);
            d.why = "the road behind an engine is a free road";
        }
    }
}

void Drivers::impatience(Driver& d, const DriverCar& c, float dt) {
    if (c.inJunction || c.fast || d.act == DriverAct::Out || d.act == DriverAct::Hide || d.act == DriverAct::Stall) return;
    const DriverWays& w = driverWays(d.kind);
    const std::vector<DriverCar>& all = m_f.cars;
    // Who is it that does not move? The first of the column, and what does he stop for?
    const DriverCar* first = nullptr;
    int cars = 0;
    for (int n = c.sees.ahead; n >= 0 && n < (int)all.size() && cars < 7; ++cars) {
        const DriverCar& o = all[(size_t)n];
        if (o.speed > 1.2f || !sameRoad(o, c)) break;
        first = &o;
        if (o.sees.gap > 9.0f) break;
        n = o.sees.ahead;
    }
    const float short_ = 1.0f - 0.65f * d.heat;              // patience, on a bad day
    if (first && c.speed < 0.6f) {
        const Driver* o = driver(first->id);
        const bool lawful = (first->sees.halt & (HaltLight | HaltCrossing | HaltTurn | HaltJunction)) != 0;
        const float asleep = o ? o->greenFor : 0.0f;
        if (!lawful && first->sees.green && asleep > 1.2f + 0.35f * d.patience * short_ && first->speed < 0.3f && cars <= 2) {
            // The commonest horn there is.
            if (d.roll() < (0.25f + w.horn) * dt * 4.0f) {
                horn(d, d.temper > 0.7f ? 0.9f : 0.25f, 2.6f);
                d.why = kAsleep;
                if (d.roll() < 0.5f) say(d, (int)DriverOn::Asleep, DriverTone::Loud, 7.0f, 24.0f);
            }
        } else if (!lawful && d.held > d.patience * short_ && !(first->sees.halt & HaltExit)) {
            if (d.roll() < w.horn * dt * (o && (o->act == DriverAct::Park || o->act == DriverAct::Out) ? 1.0f : 0.6f)) {
                horn(d, 0.3f + 0.9f * d.heat * d.temper, 3.5f + 5.0f * (1.0f - d.heat));
                d.why = "somebody stands in the lane for no good reason";
                if (d.roll() < 0.45f) say(d, (int)DriverOn::Blocked, DriverTone::Loud, 7.0f, 24.0f);
            }
            if (d.held > 5.0f && c.lanes > 1 && d.pushy > 0.3f) d.will.stay = false;
        }
    }
    // The headlights, at whoever goes slower than one would like.
    if (d.pushy > 0.8f && c.sees.gap < 9.0f && c.sees.speed > 3.0f && c.sees.speed < 0.75f * c.limit * d.pace && d.flash <= 0.0f && d.honkRest <= 0.0f && d.roll() < 0.25f * dt) {
        d.flash = 0.5f; d.honkRest = 3.0f; d.why = "the one in front is slow";
        if (c.sees.ahead >= 0) {
            const auto i = m_all.find(all[(size_t)c.sees.ahead].id);
            // Some move over for it. Some go slower, on principle.
            if (i != m_all.end()) { if (i->second.kind == DriverKind::RuleKeeper || i->second.kind == DriverKind::Hothead) i->second.will.pace *= 0.9f; else i->second.will.side = 1; }
        }
    }
    if (d.close && d.flow < 0.25f && d.heat > 0.35f && d.roll() < 0.03f * dt) say(d, (int)DriverOn::Jam, DriverTone::Mutter, 18.0f, 13.0f);
}

} // namespace pm
