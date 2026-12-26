// DriversSlips.cpp - nobody drives like the book: engines die at the green, eyes close at
// the red, the right turn was the one before this. And what a driver's present business
// asks of the car, whatever file it began in (goOn). See Drivers.h.
#include "Drivers.h"
#include "DriversWords.h"
#include "../world/LandHeight.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

void Drivers::slips(Driver& d, const DriverCar& c, float dt) {
    const DriverWays& w = driverWays(d.kind);
    const bool first = c.sees.ahead < 0 || c.sees.gap > 14.0f;

    // ---- the light has just changed ----
    if (free(d) && !c.fast && first && c.sees.green && !d.wasGreen && d.stood > 1.5f && c.sees.toLine > -1.0f && c.sees.toLine < 9.0f && bustle > 0.0f) {
        const float u = d.roll() / std::max(bustle, 0.01f), tired = 1.0f + d.bored;
        if (u < w.stall * (1.0f + d.fright + (d.honks ? 0.5f : 0.0f))) {
            begin(d, DriverAct::Stall, 2.2f + 3.0f * d.roll() + (d.kind == DriverKind::Learner ? 1.5f : 0.0f), "the clutch came up too fast");
            ++counts.stalls;
            d.fright = std::min(d.fright + 0.2f * (1.0f - d.nerve), 1.0f);
            say(d, (int)DriverOn::Stall, DriverTone::Mutter, 5.0f, 14.0f);
        } else if (u < w.stall + w.dozes * tired) {
            // They wake up by themselves, but a horn is quicker (Drivers::horn).
            begin(d, DriverAct::WakeUp, 2.5f + 5.5f * d.roll(), d.kind == DriverKind::OnPhone ? "is reading something" : d.kind == DriverKind::Parent ? "is busy with the back seat" : "has not seen that it is green");
            ++counts.dozes;
        }
    }

    // ---- the junction ahead: what they show, and whether it is what they do ----
    if (!c.inJunction && c.node >= 0 && c.node != d.turnNode && c.left > 40.0f) {
        d.turnNode = c.node; d.turnPick = -2; d.turnShow = -9;
        if (!c.fast && c.turn != 0 && c.turn > -2 && d.roll() < w.miss * bustle) {
            // The lamp has said right since the last street, and then it was not that one after all.
            d.turnPick = 0; d.turnShow = c.turn;
            ++counts.misses;
            d.why = "meant to turn here, and sees too late that it is here";
        } else if (d.roll() > 0.25f + w.signals) d.turnShow = 0;                // where they go is nobody's business
    }
    if (c.node == d.turnNode && d.turnPick > -2 && d.will.turn == -2) d.will.turn = d.turnPick;
    // Early like the book, or when the wheel is already round.
    d.blink = -9.0f;
    if (!c.changing) {
        const float from = 12.0f + 40.0f * w.signals;
        if (c.node == d.turnNode && d.turnShow > -9) d.blink = d.turnShow != 0 && c.left < from ? (float)d.turnShow : 0.0f;
        else if (c.turn != 0 && c.turn > -2 && c.left > from) d.blink = 0.0f;
        if (d.leftOn && d.blink <= 0.0f && c.turn == 0) d.blink = (float)d.leftSide;
    }

    // ---- somebody's bad day ----
    if (free(d) && !c.inJunction && !c.fast && w.nosy > 0.1f && c.link != d.gawpLink && c.speed > 3.0f)
        for (const Vec3& t : m_trouble) {
            const Vec3 rel = t - c.pos;
            const float on = dot(rel, c.fwd);
            if (on < 6.0f || on > 34.0f || lengthXZ(rel) > 36.0f || std::fabs(Land::over(t) - Land::over(c.pos)) > 3.0f) continue;
            d.gawpLink = c.link;
            if (d.roll() < w.nosy) {
                begin(d, DriverAct::Gawp, 4.0f + 4.0f * w.nosy, "something has happened over there", 0);
                ++counts.gawps;
                say(d, (int)DriverOn::Gawp, DriverTone::Mutter, 20.0f, 12.0f);
            }
            break;
        }

    // ---- whims ----
    if (d.chance > 0.0f || !free(d) || c.inJunction || c.fast || c.changing) return;
    d.chance = 9.0f + 26.0f * d.roll();
    if (d.kind == DriverKind::Tourist || (d.kind == DriverKind::HailRide && d.roll() < 0.5f)) {
        begin(d, DriverAct::Search, 7.0f + 8.0f * d.roll(), "it must be one of these");
        ++counts.searches;
        say(d, (int)DriverOn::Lost, DriverTone::Mutter, 20.0f, 13.0f);
        return;
    }
    // A door in the second row. Only where there is a lane left to go by in, one to a street, away
    // from the corners: a city that has to stop for it altogether is no fun for anybody.
    if (d.roll() < 1.4f * w.parks && c.lanes >= 2 && c.lane == c.lanes - 1 && c.s > 24.0f && c.left > 38.0f && c.speed > 2.0f && c.speed < 13.0f && !m_parkedOn.count((uint32_t)c.link)) {
        int near_ = 0;
        for (const DriverCar& o : m_f.cars) if (lengthXZ(o.pos - c.pos) < 170.0f) { const Driver* k = driver(o.id); near_ += k && k->act == DriverAct::Park; }
        if (near_ >= 2) return;
        const bool van = d.kind == DriverKind::LateVan || d.kind == DriverKind::Tradesman;
        begin(d, DriverAct::Park, (van ? 12.0f : 7.0f) + 9.0f * d.roll(), van ? "a parcel, one minute" : d.kind == DriverKind::Cabbie ? "somebody gets out here" : "the passenger must be here somewhere");
        ++m_parkedOn[(uint32_t)c.link];
        ++counts.parks;
        say(d, (int)DriverOn::Parked, DriverTone::Plain, 20.0f, 14.0f);
    }
    (void)dt;
}

// What an act asks of the car. The first lines are what some do all the time.
void Drivers::goOn(Driver& d, const DriverCar& c, float dt) {
    DriverWill& v = d.will;
    const float t = (float)std::fmod(m_f.seconds, 4096.0) + 100.0f * unit01(d.seed ^ 77u);
    if (!c.fast && !c.inJunction && c.speed > 2.0f) {
        if (d.kind == DriverKind::OnPhone) v.lean = 0.26f * std::sin(0.55f * t) + 0.10f * std::sin(1.3f * t);
        else if (d.kind == DriverKind::Sleepy) v.lean = 0.30f * std::sin(0.3f * t);
        else if (d.kind == DriverKind::Music && d.cheer > 0.4f) v.lean = 0.16f * std::sin(1.9f * t);
        else if (d.kind == DriverKind::Nervous) v.lean = 0.15f;             // away from what comes towards them
        const float most = std::max(c.room - 0.15f, 0.0f);
        v.lean = clampf(v.lean, -0.5f * most, most);
    }
    switch (d.act) {
    case DriverAct::Thank: d.hazard = std::max(d.hazard, 0.2f); break;
    case DriverAct::Stall:
        v.shut = true;
        if (d.since > 1.4f) d.hazard = 0.3f;
        if (d.left <= 0.0f) { d.why = "it runs again"; d.fright = std::min(d.fright + 0.1f * (1.0f - d.nerve), 1.0f); }
        break;
    case DriverAct::WakeUp:
        v.shut = true;
        // The green has gone without them: nothing to wake up for any more.
        if (!c.sees.green && d.since > 0.5f) d.left = 0.0f;
        if (d.left <= 0.0f && d.since > 1.0f) {
            say(d, (int)DriverOn::Dozed, DriverTone::Mutter, 8.0f, 14.0f);
            if (d.kind == DriverKind::Sleepy) { v.foot = 1.3f; v.pace = 1.25f; }
        }
        break;
    case DriverAct::Search:
        v.cap = std::min(v.cap, 5.2f + 1.2f * std::sin(0.8f * t)); v.stay = true;
        if (c.lanes > 1 && c.lane < c.lanes - 1) v.side = 1;
        // The street, at last. Or one like it.
        if (d.left <= 0.5f && d.kind == DriverKind::Tourist && c.left > 40.0f && c.turn == 0) { d.turnNode = c.node; d.turnPick = d.roll() < 0.6f ? 1 : -1; d.turnShow = -9; d.why = "that was it. Or this is"; }
        break;
    case DriverAct::Park:
        d.hazard = 0.3f; v.stay = true; v.lean = clampf(c.room - 0.1f, 0.0f, 0.30f);
        if (d.since > 0.9f) v.shut = true;
        // Stood there, a van driver takes the thing round from the back.
        if (d.stood > 0.8f && d.since < 6.0f && d.left > 7.5f && !d.other && (d.kind == DriverKind::LateVan || d.kind == DriverKind::Tradesman) && d.close && m_out.size() < 5) {
            d.other = d.id;
            Outing o;
            o.car = d.id; o.seed = d.seed; o.kind = d.kind; o.errand = true;
            const Vec3 r(c.fwd.z, 0.0f, -c.fwd.x);
            o.door = o.pos = c.pos + c.fwd * (0.3f * c.halfLength) - r * (c.halfWidth + 0.42f) - Vec3(0, c.high, 0);
            o.look = c.pos - c.fwd * (c.halfLength + 0.65f) - Vec3(0, c.high, 0);
            for (Vec3* p : { &o.door, &o.look }) p->y += Land::streetAt(p->x, p->z) - Land::streetAt(c.pos.x, c.pos.z);
            o.pos = o.door;
            o.yaw = std::atan2(-r.x, -r.z);
            m_out.push_back(o);
        }
        for (const Outing& o : m_out) if (o.car == d.id) d.left = std::max(d.left, 0.4f);         // not without them
        break;
    case DriverAct::Gawp: {
        bool there = false;
        for (const Vec3& p : m_trouble) there = there || (lengthXZ(p - c.pos) < 36.0f && dot(p - c.pos, c.fwd) > -5.0f);
        v.cap = std::min(v.cap, 3.6f); v.late = std::max(v.late, 0.6f);
        if (!there) d.left = 0.0f;
        break;
    }
    case DriverAct::Shaken: v.shut = true; if (d.since > 0.8f) d.hazard = 0.3f; break;
    case DriverAct::Out: v.shut = true; d.hazard = 0.3f; break;
    case DriverAct::Hide: v.shut = true; d.hazard = 0.0f; if (d.left <= 0.0f) say(d, (int)DriverOn::GoneQuiet, DriverTone::Mutter, 10.0f, 12.0f); break;
    case DriverAct::Bolt: v.pace = 1.3f; v.foot = 1.3f; v.gap = 0.75f; v.late = 0.0f; v.stay = false; v.takes = true; v.gives = false; break;
    default: break;
    }
    v.flash = d.flash > 0.0f && std::fmod(d.flash, 0.30f) > 0.12f;
    (void)dt;
}

} // namespace pm
