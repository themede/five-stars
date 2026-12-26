// See TowerAlarm.h.
#include "TowerAlarm.h"
#include <algorithm>
#include <cmath>

namespace pm {

void TowerAlarm::begin(int tower) {
    if (m_tower == tower) return;
    quiet();
    m_tower = tower;
}
void TowerAlarm::bell(int tower, const std::string& why) {
    begin(tower);
    if (m_bell) return;
    m_bell = true; m_since = 0; m_why = why; m_false = m_flames.empty();
}
void TowerAlarm::fire(int tower, int storey, const Vec3& at) {
    begin(tower);
    m_storey = storey; m_since = 0; m_heads.clear(); m_fought = false;
    m_flames.push_back({ at, .06f, 0 });
    m_crew = 0;
}
void TowerAlarm::cut(int tower, float seconds) { begin(tower); m_dark = seconds; }
void TowerAlarm::restore() { m_dark = 0; }
void TowerAlarm::stick(TowerLifts& lifts, int car) {
    if (lifts.tower() < 0) return;
    if (m_tower != lifts.tower()) begin(lifts.tower());
    lifts.stick(car);
    m_stuck = car; m_engineer = 0; m_pried = 0;
}

std::string TowerAlarm::help(int which, TowerLifts& lifts) {
    if (m_stuck < 0) return "";
    switch (which) {
    case 0:
        if (m_engineer > 0) return "\"Yes, yes. A man is on the stairs.\"";
        m_engineer = 26 + 20 * rnd();
        return "\"Hello? Keep calm. The engineer is coming up.\"";
    case 1:
        if (lifts.pry(m_stuck)) { if (lifts.car(m_stuck).door > .95f) return "The doors are open. Mind the step."; return "They give a little. Again."; }
        return "Behind the doors there is brick. The floor is a man's height away.";
    default: {
        // Weight on one side and then on the other: old brakes let go of a car by inches.
        ++m_pried;
        LiftCar& c = lifts.car(m_stuck);
        c.jolt = 1;
        float best = 1e9f;
        for (int i = 0; i < lifts.storeys(); ++i) if (std::fabs(lifts.landing(i) - c.y) < std::fabs(best)) best = lifts.landing(i) - c.y;
        const float step = std::min(.30f, std::fabs(best));
        c.y += best > 0 ? step : -step;
        return std::fabs(best) - step < .42f ? "It drops a hand and holds. The doors are level, nearly." : "It drops a hand and holds.";
    }
    }
}

float TowerAlarm::smoke(const Vec3& p) const {
    if (m_flames.empty()) return 0;
    float all = 0;
    for (const TowerFlame& f : m_flames) {
        const float d = lengthXZ(f.pos - p), up = p.y - f.pos.y;
        if (up < -1 || up > 3.4f) continue;
        // It fills a room from the ceiling down: who stoops breathes longer.
        all += f.size * clampf(1.2f - d / 9.0f, 0.0f, 1.0f) * clampf((up - .5f) / 1.2f, .15f, 1.0f);
    }
    return std::min(1.0f, all * .6f + m_ceiling * .3f * (lengthXZ(m_flames.front().pos - p) < 14 ? 1.0f : 0.0f));
}

TowerAlarmGive TowerAlarm::update(const TowerAlarmFeed& f, TowerStore& store, TowerLifts& lifts, TowerFolk& folk) {
    TowerAlarmGive give;
    m_now = f.seconds;
    m_spraying = f.spray;
    m_spray = f.player + Vec3(0, 1.15f, 0) + f.fwd * .35f;
    m_aim = f.fwd;
    // Something of itself: not often, never twice at once, only where the player is to see it.
    if (f.tower >= 0 && m_flames.empty() && !m_bell && m_dark <= 0 && m_stuck < 0 && (m_chance -= f.dt) <= 0) {
        m_chance = 60;
        const float d = rnd();
        const TowerFloor* s = store.get(f.tower, f.storey);
        if (f.car >= 0 && lifts.car(f.car).state == LiftState::Moving && d < .035f) { stick(lifts, f.car); give.notes.push_back("The lift stops between two floors."); }
        else if (d > .985f && f.storey > 0) { cut(f.tower, 45 + 40 * rnd()); give.notes.push_back("The lights go out, all down the building."); }
        else if (d > .965f && s && f.storey > 0 && !s->s->spots.empty()) {
            const TowerSpot& p = s->s->spots[(size_t)(rnd() * (float)s->s->spots.size()) % s->s->spots.size()];
            if (lengthXZ(p.pos - f.player) > 6) fire(f.tower, f.storey, p.pos + Vec3(std::sin(p.yaw), 0, std::cos(p.yaw)) * .7f);
        }
    }
    if (m_dark <= 0 && lifts.tower() >= 0 && !lifts.powered()) lifts.power(true);      // whoever ended it, it is over
    if (m_tower < 0) return give;
    m_since += f.dt;

    // ---- the current ----
    if (m_dark > 0) {
        m_dark -= f.dt;
        if (lifts.tower() == m_tower) lifts.power(false);
        if (m_dark <= 0 && f.tower == m_tower) give.notes.push_back("The lights come back.");
    }

    // ---- a lift that stands ----
    if (m_stuck >= 0) {
        if (m_engineer > 0 && (m_engineer -= f.dt) <= 0) {
            lifts.release(m_stuck);
            m_stuck = -1;
            if (f.car >= 0) give.notes.push_back("Somewhere above a hammer strikes twice, and it moves.");
        } else if (lifts.car(m_stuck).state != LiftState::Stuck) m_stuck = -1;
        else if (f.car != m_stuck && lifts.car(m_stuck).wait > 60) { lifts.release(m_stuck); m_stuck = -1; }
        else if (f.car == m_stuck && m_engineer <= 0 && lifts.car(m_stuck).wait > 75) help(0, lifts);            // the porter has noticed
    }

    // ---- fire ----
    TowerFloor* s = store.get(m_tower, m_storey);
    if (!m_flames.empty() && s) {
        float all = 0;
        for (TowerFlame& q : m_flames) {
            // Water from above, and from the player's hands: a cone four metres long.
            float wet = 0;
            for (const Vec3& h : m_heads) if (lengthXZ(h - q.pos) < 2.6f) wet += .10f;
            if (f.spray && f.tower == m_tower && f.storey == m_storey) {
                const Vec3 d = q.pos + Vec3(0, .3f, 0) - m_spray;
                const float away = length(d);
                if (away < 4.2f && dot(d, f.fwd) > away * .86f) { wet += .55f; m_fought = true; }
            }
            q.wet = lerpf(q.wet, wet, std::min(1.0f, 3 * f.dt));
            q.size = clampf(q.size + f.dt * (.030f * (1.2f - q.size) - q.wet), 0.0f, 1.0f);
            all += q.size;
        }
        // It jumps to what stands near.
        if (m_flames.size() < 14 && rnd() < f.dt * .05f * all) {
            const TowerFlame& from = m_flames[(size_t)(rnd() * (float)m_flames.size()) % m_flames.size()];
            const float a = 2 * PI * rnd(), d = .7f + .7f * rnd();
            const Vec3 p = from.pos + Vec3(std::sin(a) * d, 0, std::cos(a) * d);
            if (from.size > .35f && from.wet < .05f && s->s->roomAt(p + Vec3(0, .5f, 0)) == s->s->roomAt(from.pos + Vec3(0, .5f, 0))) m_flames.push_back({ p, .05f, 0 });
        }
        m_ceiling = clampf(m_ceiling + f.dt * (.03f * all - .02f), 0.0f, 1.0f);
        if (m_ceiling > .35f && m_heads.empty())
            for (const Vec3& h : s->s->sprinklers) for (const TowerFlame& q : m_flames) if (lengthXZ(h - q.pos) < 3.2f) { m_heads.push_back(h); break; }
        if (!m_bell && (m_ceiling > .18f || (m_since > 14 && all > .4f))) bell(m_tower, "fire");
        m_flames.erase(std::remove_if(m_flames.begin(), m_flames.end(), [](const TowerFlame& q) { return q.size <= .012f; }), m_flames.end());
        // Six men with an axe, if it lasts.
        if (m_bell) m_crew += f.dt;
        if (m_crew > 75) for (TowerFlame& q : m_flames) q.size -= .06f * f.dt * 3;
        if (m_flames.empty()) {
            m_quiet = 12;
            if (m_fought) { give.thanks = 60; give.notes.push_back("The fire is out, and it was you. The house says thank you: 60 dollars."); }
            else if (f.tower == m_tower) give.notes.push_back(m_crew > 75 ? "The firemen have it out." : "The fire is out.");
        }
        if (f.tower == m_tower && f.storey == m_storey) {
            for (const TowerFlame& q : m_flames) if (lengthXZ(q.pos - f.player) < .35f + .5f * q.size) give.health -= 9 * q.size * f.dt;
            const float air = smoke(f.player + Vec3(0, 1.6f, 0));
            if (air > .5f && (m_cough -= f.dt) <= 0) { m_cough = 2; give.health -= 2.5f * air; }
        }
    } else if (!m_flames.empty()) {
        // Nobody looks: it goes the way it would have gone.
        m_crew += f.dt;
        if (m_crew > 110) { m_flames.clear(); m_quiet = 5; }
    }
    if (m_bell) {
        if (lifts.tower() == m_tower && m_dark <= 0) lifts.recall();
        if (m_flames.empty()) {
            if (m_false && m_since > 40) m_quiet = std::max(m_quiet, .01f);
            if (m_quiet > 0 && (m_quiet -= f.dt) <= 0) {
                m_bell = false; m_heads.clear(); m_ceiling = 0;
                if (lifts.tower() == m_tower) lifts.reset(m_tower, (uint32_t)(m_since * 100));
                if (f.tower == m_tower) give.notes.push_back(m_false ? "The bell stops. A false alarm, says the porter, looking round." : "The bell stops. People come back up.");
                folk.clear();                                   // the storeys fill again as the hour has them
                m_storey = -1;
            }
        }
    }
    if (!m_bell && m_flames.empty() && m_dark <= 0 && m_stuck < 0) m_tower = -1;
    return give;
}

void TowerAlarm::show(EventScene& out) const {
    const float t = (float)std::fmod(m_now, 600.0);
    auto noise = [](float a) { return std::sin(a * 12.9f) * .5f + std::sin(a * 7.3f + 1.7f) * .5f; };
    int n = 0;
    for (const TowerFlame& q : m_flames) {
        ++n;                                                    // the tongues themselves are TowerRender's
        for (int i = 0; i < 5; ++i) {
            const float k = std::fmod(t * .22f + (float)i * .2f + (float)n * .07f, 1.0f);
            EventPuff p;
            p.pos = q.pos + Vec3(1.6f * k * noise((float)(i * 3 + n)), std::min(2.6f, .8f + 4 * k), 1.6f * k * noise((float)(i * 5 + n) + 2));
            p.vel = Vec3(.2f, .3f, 0);
            p.size = .35f + 1.3f * k; p.alpha = .34f * q.size * (1 - k); p.rnd = (float)i * .2f;
            out.puffs.push_back(p);
        }
        if (n <= 3) { EventLight l; l.pos = q.pos + Vec3(0, .5f + .6f * q.size, 0); l.color = Vec3(1, .42f, .12f); l.power = 130 * q.size * (.85f + .25f * noise(t * 3 + (float)n)); l.range = 9; out.lights.push_back(l); }
    }
    for (size_t h = 0; h < m_heads.size() && h < 6; ++h)
        for (int i = 0; i < 9; ++i) {
            const float k = std::fmod(t * 1.9f + (float)i * .111f + (float)h * .3f, 1.0f), a = (float)i * 2.4f + (float)h;
            EventPuff p;
            p.pos = m_heads[h] + Vec3(std::sin(a) * 1.5f * k, -2.6f * k * k - .1f, std::cos(a) * 1.5f * k);
            p.vel = Vec3(0, -4, 0); p.size = .10f + .10f * k; p.alpha = .35f; p.wet = true;
            out.puffs.push_back(p);
        }
    if (m_spraying)
        for (int i = 0; i < 16; ++i) {
            const float k = std::fmod(t * 1.7f + (float)i * .0625f, 1.0f);
            EventPuff p;
            p.pos = m_spray + m_aim * (4.0f * k) + Vec3(.35f * k * noise((float)i * 3.1f), -.25f * k * k, .35f * k * noise((float)i * 5.3f));
            p.vel = m_aim * 6.0f; p.size = .08f + .5f * k; p.alpha = .55f * (1 - k); p.wet = false;
            out.puffs.push_back(p);
        }
}

} // namespace pm
