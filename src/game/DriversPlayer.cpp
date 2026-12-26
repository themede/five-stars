// DriversPlayer.cpp - what they make of the player: somebody at a kerb who would like to
// cross, somebody who stands in the road and does not, a car that crawls, a car that cuts
// in, a car that has just gone through their door; and a shot. See Drivers.h.
#include "Drivers.h"
#include "DriversWords.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {

void Drivers::player(Driver& d, const DriverCar& c, float dt) {
    if (c.fast || d.act == DriverAct::Hide || d.act == DriverAct::Bolt || d.act == DriverAct::Out) { d.inWay = d.crawl = 0.0f; return; }
    const DriverWays& w = driverWays(d.kind);
    const Vec3 rel = m_f.player - c.pos, right(c.fwd.z, 0.0f, -c.fwd.x);
    const float on = dot(rel, c.fwd), side = dot(rel, right), away = lengthXZ(rel), his = lengthXZ(m_f.playerVel);
    const bool level = std::fabs(Land::over(m_f.player) - Land::over(c.pos)) < 3.0f;
    if (away > 60.0f || !level || (!m_f.afoot && !m_f.driving)) { d.inWay = d.crawl = d.rest = 0.0f; d.hadOut = false; if (d.act == DriverAct::Tail || d.act == DriverAct::Protest || d.act == DriverAct::Edge || d.act == DriverAct::GiveWay) end(d); return; }

    // A car that has had to do with him knows him again; a cabbie talks to other cabbies.
    if (d.close && away < 9.0f && c.speed < 1.0f && m_name[1] >= 2 && d.kind == DriverKind::Cabbie && m_f.seconds - d.spoke > 60.0 && d.roll() < 0.2f * dt) say(d, (int)DriverOn::KnowsHim, DriverTone::Mutter, 60.0f, 9.0f);

    // =============================== after him ===============================
    if (d.act == DriverAct::Tail) {
        d.will.pace = 1.2f; d.will.gap = 0.75f; d.will.foot = 1.3f; d.will.stay = false; d.will.late = 0.0f;
        if (on > 5.0f && !c.inJunction && c.left > 34.0f) {                 // which way did he go?
            const float turn = side / std::max(on, 1.0f);
            d.will.turn = on > c.left + 4.0f && std::fabs(turn) > 0.35f ? (turn > 0.0f ? 1 : -1) : 0;
        } else if (on < -12.0f) d.left = std::min(d.left, 1.0f);           // behind already: that will do
        if (on > 0.0f && on < 14.0f && d.roll() < 0.5f * dt) { d.flash = 0.6f; horn(d, 0.7f, 2.5f); say(d, (int)DriverOn::Tail, DriverTone::Loud, 6.0f, 26.0f); }
        if (c.speed < 0.4f && his < 0.5f && away < 13.0f && d.since > 3.0f && d.roll() < w.argues * dt) { const float g = d.grudge; end(d); d.papersDone = false; d.grudge = g; getOut(d, c, true, false, 0); }
        return;
    }

    if (m_f.afoot) {
        const bool inLane = on > 0.0f && on < 14.0f + c.halfLength && std::fabs(side) < c.halfWidth + 0.75f;
        const float nose = on - c.halfLength;
        // =============================== he stands in front ===============================
        if (inLane && nose < 9.0f && c.speed < 2.0f) d.inWay += dt; else d.inWay = std::max(d.inWay - 2.0f * dt, 0.0f);
        // Straight across the bonnet, at speed.
        if (inLane && nose < 0.55f * c.speed + 1.0f && c.speed > 4.0f && c.accel < -3.0f && m_f.seconds - d.missed > 12.0) {
            d.missed = m_f.seconds;
            d.fright = std::min(d.fright + 0.7f * (1.1f - d.nerve), 1.0f); d.heat = std::min(d.heat + 0.6f * d.temper, 1.0f);
            d.why = "he has run out in front of the bonnet";
            if (w.horn > 0.05f) horn(d, 0.4f + 0.9f * d.temper, 2.0f);
            say(d, (int)DriverOn::NearMiss, d.nerve < 0.3f ? DriverTone::Plain : DriverTone::Loud, 4.0f, 28.0f);
            if (d.fright > 0.65f && free(d)) begin(d, DriverAct::Shaken, 2.0f + 3.0f * d.fright, "that was close");
            return;
        }
        // =============================== he would like to cross ===============================
        // Beside the lane ahead, on his feet, looking over or stepping off: the polite ones stop and wave.
        const bool waits = on > c.halfLength + 5.0f && on < 32.0f && std::fabs(side) > c.halfWidth + 0.5f && std::fabs(side) < 6.5f && his < 2.2f &&
                           (dot(m_f.playerFwd, right) * side < -0.55f * std::fabs(side) || dot(m_f.playerVel, right) * side < -0.4f * std::fabs(side));
        if (free(d) && waits && !c.inJunction && c.speed > 1.0f && c.speed < 14.0f && !m_f.armed && m_f.seconds - d.waved > 25.0 && c.sees.gap > on && d.courtesy > 0.55f && d.heat < 0.6f && m_acts[(int)DriverAct::GiveWay] < 2
            && on - c.halfLength - 3.5f > c.speed * c.speed / 5.0f) {
            d.waved = m_f.seconds;
            if (d.roll() < d.courtesy) { begin(d, DriverAct::GiveWay, 6.5f, "somebody would like to cross"); ++counts.waved; }
        }
        if (d.act == DriverAct::GiveWay) {
            d.will.ghost = std::max(on - c.halfLength - 3.2f, 0.0f);
            if (c.speed < 1.0f && d.flash <= 0.0f && d.since > 1.0f && d.left > 2.0f && d.honkRest <= 0.0f) { d.flash = 0.5f; d.honkRest = 4.0f; say(d, (int)DriverOn::Wave, DriverTone::Kind, 8.0f, 18.0f); }
            if (inLane) d.left = std::max(d.left, 1.2f);                    // he is on his way
            else if (on < c.halfLength || away > 36.0f) d.left = 0.0f;
            d.inWay = 0.0f;
            return;
        }
        // Going round him, a hand wide: that is worth a word too.
        if (d.inWay <= 0.0f && c.speed > 2.0f && std::fabs(on) < 2.5f && std::fabs(side) < 3.4f && his < 1.0f && m_f.seconds - d.missed > 15.0 && !c.inJunction) {
            d.missed = m_f.seconds;
            if (d.roll() < 0.2f + 0.5f * d.temper) say(d, (int)DriverOn::InWay, d.temper > 0.5f ? DriverTone::Loud : DriverTone::Plain, 8.0f, 14.0f);
        }
        if (d.inWay <= 0.0f) { if (d.act == DriverAct::Protest || d.act == DriverAct::Edge || d.act == DriverAct::Round) d.left = std::min(d.left, 0.2f); return; }

        // A gun in his hand changes what one has to say about it.
        if (m_f.armed && away < 16.0f && d.act != DriverAct::Shaken) {
            if (d.nerve < 0.75f) { begin(d, DriverAct::Hide, 5.0f + 4.0f * d.roll(), "he has a gun"); ++counts.hides; d.fright = 1.0f; }
            return;
        }
        d.rest = std::max(d.rest - dt, 0.0f);
        const float patience = 0.8f + 0.45f * d.patience * (1.0f - 0.6f * d.heat - 0.3f * std::min(d.grudge, 1.0f));
        if (d.inWay > patience) {
            d.heat = std::min(d.heat + 0.09f * d.temper * dt, 1.0f);
            if (free(d) && d.rest <= 0.0f) {
                begin(d, DriverAct::Protest, 4.0f, "he stands in the road"); ++counts.protests;
                if (d.honkRest <= 0.0f && d.roll() < w.horn * 1.4f) horn(d, 0.25f + 0.8f * d.heat, 2.0f);
                say(d, (int)(d.inWay > 1.8f * patience ? DriverOn::InWayAgain : DriverOn::InWay), d.courtesy > 0.6f ? DriverTone::Plain : DriverTone::Loud, 3.5f, 26.0f);
                d.rest = 2.0f + 0.5f * d.patience * (1.2f - d.heat);
            } else if (d.act == DriverAct::Protest && d.since > 2.4f) {
                // Three ways to go on: creep up to his shins, go round, or get out and say it to his face.
                if (d.inWay > 2.0f * patience + 5.0f && !d.hadOut && m_out.size() < 4) {
                    d.hadOut = true;
                    const float u = d.roll();
                    if (d.temper > 0.45f && d.heat > 0.35f && u < w.argues) { getOut(d, c, true, false, 0, 1); return; }
                    // Somebody who stands in a road and does not hear a horn: that need not be cheek.
                    if (d.temper < 0.35f && u < d.courtesy + 0.15f && d.nerve > 0.2f) { getOut(d, c, false, false, 0, 2); return; }
                    if (w.papers > 0.85f) { end(d); d.why = "rings somebody whose job this is"; say(d, (int)DriverOn::CallLaw, DriverTone::Plain, 0.0f, 20.0f); d.rest = 8.0f; return; }
                }
                end(d);
                if (c.lanes > 1 && d.pushy > 0.3f) { begin(d, DriverAct::Round, 5.0f, "goes round him then"); ++counts.rounds; }
                else if (d.pushy > 0.55f) { begin(d, DriverAct::Edge, 3.0f, "a bumper is an argument too"); ++counts.edges; }
            }
        }
        if (d.act == DriverAct::Protest) d.will.room = std::max(d.will.room, 1.4f);
        if (d.act == DriverAct::Edge) { d.will.room = 0.0f; d.will.cap = 0.9f; d.will.late = 0.0f; }
        if (d.act == DriverAct::Round) { d.will.side = c.lane > 0 ? -1 : 1; d.will.stay = false; }
        return;
    }

    // =============================== he drives ===============================
    const float gap = on - c.halfLength - m_f.playerHalf, room = std::fabs(side) - c.halfWidth - m_f.playerWide;
    const bool same = dot(m_f.playerFwd, c.fwd) > 0.6f, ahead = on > 0.0f && gap < 24.0f && room < 0.2f;
    if (ahead && same) {
        // In ahead of them with a metre to spare.
        if (gap < 0.65f * c.speed + 0.5f && d.wallWas > 20.0f && c.speed > 4.0f && m_f.seconds - d.missed > 10.0) {
            d.missed = m_f.seconds;
            d.heat = std::min(d.heat + 0.7f * d.temper, 1.0f); d.fright = std::min(d.fright + 0.4f * (1.0f - d.nerve), 1.0f); d.grudge = std::min(d.grudge + 0.4f * d.temper, 1.5f);
            d.why = "he has pushed in";
            if (d.roll() < w.horn * 1.3f) horn(d, 0.5f + 0.9f * d.temper, 2.5f);
            say(d, (int)DriverOn::Cut, DriverTone::Loud, 6.0f, 26.0f);
            if (free(d) && d.heat > 0.75f && d.roll() < w.follows && m_acts[(int)DriverAct::Tail] < 1) { begin(d, DriverAct::Tail, 16.0f + 14.0f * d.roll(), "nobody does that to him"); ++counts.tails; }
        }
        // He crawls, and it is no jam he crawls in.
        const bool jam = c.sees.halt != 0 || c.sees.gap < gap;
        if (gap < 9.0f && his < 0.5f * c.limit * d.pace && !jam) d.crawl += dt; else d.crawl = std::max(d.crawl - 2.0f * dt, 0.0f);
        if (d.crawl > 1.5f + 0.8f * d.patience * (1.0f - 0.6f * d.heat)) {
            d.will.stay = false;
            if (d.pushy > 0.5f) d.will.side = c.lane > 0 ? -1 : 0;
            if (d.honkRest <= 0.0f && d.roll() < w.horn * dt * 1.2f) {
                horn(d, 0.3f + 0.8f * d.heat, 3.5f); d.why = "he crawls along in front"; d.heat = std::min(d.heat + 0.12f * d.temper, 1.0f);
                say(d, (int)DriverOn::Slow, DriverTone::Loud, 6.0f, 26.0f);
            }
        }
    } else d.crawl = 0.0f;
    d.wallWas = ahead ? gap : 1e9f;

    // His nose beside their lane, and he would like to come in: whoever lets cars in lets him in.
    const bool begs = on > c.halfLength + 2.0f && on < 24.0f && room > 0.2f && room < 2.6f && his < 4.0f && dot(m_f.playerFwd, c.fwd) > -0.2f && dot(m_f.playerFwd, right) * side < 0.15f * std::fabs(side);
    if (free(d) && begs && !c.inJunction && c.speed > 0.8f && c.sees.gap > gap && d.grudge < 0.2f && m_f.seconds - d.waved > 20.0 && gap > c.speed * c.speed / 5.0f) {
        d.waved = m_f.seconds;
        if (d.courtesy > 0.35f + 0.4f * d.heat && m_acts[(int)DriverAct::GiveWay] < 1) { begin(d, DriverAct::GiveWay, 5.0f, "lets him in"); ++counts.waved; }
    }
    if (d.act == DriverAct::GiveWay) {
        d.will.ghost = std::max(gap - 1.5f, 0.0f); d.will.ghostSpeed = std::max(his - 0.5f, 0.0f);
        if (c.speed < 3.0f && d.flash <= 0.0f && d.honkRest <= 0.0f && d.since > 0.5f) { d.flash = 0.5f; d.honkRest = 4.0f; say(d, (int)DriverOn::LetIn, DriverTone::Kind, 8.0f, 18.0f); }
        if (room < 0.0f || on < c.halfLength) d.left = std::min(d.left, 0.4f);
    }
    // He honks at them. That can be taken in several ways.
    if (m_f.honks && on < 0.0f && on > -16.0f && room < 0.3f) {
        if (d.act == DriverAct::WakeUp || d.act == DriverAct::Search || d.act == DriverAct::Gawp) d.left = std::min(d.left, 0.3f + d.reaction);
        else if (d.act == DriverAct::Park) d.left = std::max(d.left - 2.0f * dt, 0.5f);
        d.heat = std::min(d.heat + 0.10f * d.temper, 1.0f);
        if (d.temper > 0.8f && d.roll() < 0.3f) horn(d, 0.8f, 3.0f);
    }
}

// ==================================== a bump ====================================
void Drivers::bump(uint32_t car, const Vec3& at, float speed, bool hard, bool theirs) {
    const auto i = m_all.find(car);
    const DriverCar* c = carOf(car);
    if (i == m_all.end() || !c || !(speed >= 0.0f)) return;
    Driver& d = i->second;
    if (m_f.seconds - d.bumpAt < 1.5) return;                // one knock, counted once
    const DriverWays& w = driverWays(d.kind);
    d.bumpAt = m_f.seconds; ++d.bumps;
    d.fright = std::min(d.fright + (0.10f + 0.05f * speed) * (1.2f - d.nerve), 1.0f);
    d.heat = std::min(d.heat + (theirs ? 0.1f : 0.35f + 0.04f * speed) * (0.3f + d.temper), 1.0f);
    d.blamed = theirs;
    if (!theirs) d.grudge = std::min(d.grudge + 0.25f + 0.04f * speed, 1.5f);
    for (Outing& o : m_out) if (o.car == car) { o.dollars += 60; o.settled = false; return; }                 // again, with the driver standing beside it
    say(d, (int)(theirs ? DriverOn::HitHim : hard || speed > 6.0f ? DriverOn::BumpedHard : DriverOn::Bumped), DriverTone::Loud, 0.0f, 28.0f);
    if (w.horn > 0.3f && !theirs) { d.honkRest = 0.0f; horn(d, 0.4f + d.temper, 3.0f); }
    d.papersDone = false;
    if (d.act != DriverAct::None) end(d);
    // What now? The guilty and the borrowed go; the frightened sit still; the rest get out.
    const float u = d.roll();
    if (u < w.flees && !hard && c->speed + speed > 0.5f) { begin(d, DriverAct::Bolt, 9.0f, theirs ? "nobody has seen the number plate" : "wants no trouble, and no police"); ++counts.bolts; ++counts.droveOff; if (m_endings.size() < 32) m_endings.push_back({ car, DriverDeed::DroveOff, 0, at }); return; }
    if (d.fright > 0.8f && d.nerve < 0.3f) { begin(d, DriverAct::Shaken, 5.0f + 4.0f * d.roll(), "hands on the wheel, breathing"); return; }
    if ((hard || speed > 1.5f || d.bumps > 1) && d.roll() < 0.35f + w.argues && !m_f.armed && m_out.size() < 5) { getOut(d, *c, !theirs, hard, 0); return; }
    if (!theirs && !hard && d.roll() < w.follows && m_f.driving && m_acts[(int)DriverAct::Tail] < 1) { begin(d, DriverAct::Tail, 20.0f + 15.0f * d.roll(), "he will not just drive off after that"); ++counts.tails; return; }
    begin(d, DriverAct::Shaken, 1.5f + 2.0f * d.fright, "listens whether anything rattles");
    d.papersDone = true;
}

void Drivers::choose(int n) { m_choice = n; }

// ==================================== shots ====================================
void Drivers::shots(Driver& d, const DriverCar& c) {
    for (const DriverBang& b : m_bangs) {
        const Vec3 rel = b.pos - c.pos;
        const float away = lengthXZ(rel), loud = 55.0f + 25.0f * b.size;
        if (away > loud || b.at <= d.bangAt) continue;
        const bool fresh = m_f.seconds - d.bangAt > 6.0;
        d.bangAt = m_f.seconds;
        d.fright = std::min(d.fright + (1.0f - away / loud) * (1.3f - d.nerve) + 0.15f, 1.0f);
        if (!fresh || d.act == DriverAct::Out) continue;
        if (d.fright < 0.35f) { d.why = "that was a shot, but far off"; continue; }
        const bool towards = dot(rel, c.fwd) > 0.0f, shut_in = c.sees.gap < 7.0f || (c.sees.halt & HaltExit);
        if (d.act != DriverAct::None) end(d);
        // Whoever can drive away does; whoever would have to drive past it, or cannot, goes down behind the dashboard.
        if (shut_in || (towards && away < 40.0f) || d.nerve < 0.2f) { begin(d, DriverAct::Hide, 5.0f + 8.0f * (1.0f - d.nerve) * (0.5f + d.roll()), "shots, and no way out"); ++counts.hides; }
        else { begin(d, DriverAct::Bolt, 7.0f + 5.0f * d.roll(), "shots: away from here"); ++counts.bolts; }
        if (d.roll() < 0.3f) say(d, (int)DriverOn::Shots, DriverTone::Loud, 5.0f, 26.0f);
    }
    // One in four panics in a queue and leans on the horn.
    if (d.act == DriverAct::Hide && d.since < 4.0f && unit01(d.seed ^ 5u) < 0.25f && d.honk <= 0.0f) { d.honkRest = 0.0f; horn(d, 1.2f, 1.6f); }
}

} // namespace pm
