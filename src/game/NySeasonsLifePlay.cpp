// What the player may do with a season: skate, build a snowman, throw a snowball and get
// one back, buy a fir and carry it to a door, light the great tree, take a pole of the
// dragon, ask for sweets, hold the ladder. One key for all of it; offer() says what it
// would do now.
#include "NySeasonsLifeStage.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace pm {
using namespace seasonlife;
namespace {
constexpr int   kSkates = 6, kFir = 45, kPaid = 70, kMen = 10;
constexpr float kBuild = 3.2f;                               // seconds of work for one ball of a snowman
Vec3 ahead(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
Vec3 inner(const SeasonSquare& q, const Vec3& w) {
    const Vec3 d = w - q.at;
    return Vec3(d.x * std::cos(q.yaw) - d.z * std::sin(q.yaw), 0, d.x * std::sin(q.yaw) + d.z * std::cos(q.yaw));
}
// How far outside a floor with round corners a point is (negative inside), and which way is out.
float outside(const SeasonSquare& q, float in, const Vec3& l, Vec3& out_) {
    const float r = std::min(3.0f, .38f * std::min(q.hx, q.hz)) - in, dx = std::fabs(l.x) - (q.hx - in - r), dz = std::fabs(l.z) - (q.hz - in - r);
    const float sx = l.x < 0 ? -1.0f : 1.0f, sz = l.z < 0 ? -1.0f : 1.0f;
    if (dx > 0 && dz > 0) { const float d = std::sqrt(dx * dx + dz * dz); out_ = Vec3(sx * dx / d, 0, sz * dz / d); return d - r; }
    if (dx > dz) { out_ = Vec3(sx, 0, 0); return dx - r; }
    out_ = Vec3(0, 0, sz);
    return dz - r;
}
Vec3 gate(const SeasonSquare& q) { return q.p(-q.hx - 1.15f, 0, 0); }
}

void NySeasonsLife::tell(const char* text) { if (m_notices.size() < 4) m_notices.push_back(text); }
bool NySeasonsLife::notice(char* out, int n) {
    if (m_notices.empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m_notices.front().c_str());
    m_notices.erase(m_notices.begin());
    return true;
}
bool NySeasonsLife::offer(char* out, int n) const {
    const char* s = nullptr;
    switch (m_offer) {
    case SeasonPlay::None: return false;
    case SeasonPlay::Skate: std::snprintf(out, (size_t)n, "hire skates, $%d", kSkates); return true;
    case SeasonPlay::BuyFir: std::snprintf(out, (size_t)n, "buy a fir, $%d", kFir); return true;
    case SeasonPlay::Snowman:
        s = m_making < 0                         ? "hold: roll a snowball for a snowman"
            : m_men[(size_t)m_making].parts == 1 ? "hold: the middle one"
                                                 : "hold: the head, and a carrot";
        break;
    case SeasonPlay::Snowball: s = m_snowball ? "throw the snowball" : "make a snowball"; break;
    case SeasonPlay::SetFir: s = "set the fir down"; break;
    case SeasonPlay::Switch: s = "throw the switch of the great tree"; break;
    case SeasonPlay::Pole: s = "take a pole of the dragon"; break;
    case SeasonPlay::Treat: s = "ring: trick or treat"; break;
    case SeasonPlay::Ladder: s = "hold: steady the ladder"; break;
    case SeasonPlay::LeaveIce: s = "give the skates back"; break;
    case SeasonPlay::LeavePole: s = "hand the pole back"; break;
    }
    std::snprintf(out, (size_t)n, "%s", s);
    return true;
}
void NySeasonsLife::marks(std::vector<SeasonMark>& out) const {
    if (m_day < -999999) return;
    const size_t had = out.size();
    if (seasonShare(SeasonSet::Holiday, m_day) > .97f)
        for (int q = 0; q < 2; ++q)
            if (m_squares.rink[q].good) out.push_back({ gate(m_squares.rink[q]), "Ice rink" });
    if (seasonShare(SeasonSet::Holiday, m_day) > .5f && m_squares.firs.good) out.push_back({ m_squares.firs.at, "Firs for sale" });
    if (m_fir == 1) out.push_back({ m_firAt, "The fir goes here" });
    const int y = seasonYearDay(m_day);
    if (y == 364 && m_squares.mast.good) out.push_back({ m_squares.mast.at, "New Year's Eve" });
    if (m_squares.lunar.good && dragonDances(y, 15.0f)) out.push_back({ m_squares.lunar.at, "Dragon dance" });
    for (size_t i = had; i < out.size(); ++i) eventland::lift(out[i].pos);
}

// ---- what F would do here, the nearest need first --------------------------------------------------------------
void NySeasonsLife::choose(const NySeasons& s, LifeStage& st) {
    const SeasonLifeFeed& f = st.f;
    m_offer = SeasonPlay::None; m_target = -1; m_making = -1;
    if (m_ride.on) {
        if (m_ride.body.pose == SeasonPose::Pole) m_offer = SeasonPlay::LeavePole;
        else if (!m_ride.holds && m_down <= 0)
            for (int q = 0; q < 2; ++q)
                if (m_squares.rink[q].good && lengthXZ(m_ride.pos - m_squares.rink[q].p(-m_squares.rink[q].hx + .6f, 0, 0)) < 1.7f) {
                    m_offer = SeasonPlay::LeaveIce;
                    m_target = q;
                }
        return;
    }
    if (!f.afoot) return;
    const std::vector<SeasonPlace>& all = s.places();
    if (m_snowball) { m_offer = SeasonPlay::Snowball; return; }
    if (m_fir == 1) { if (lengthXZ(f.player - m_firAt) < 2.6f) m_offer = SeasonPlay::SetFir; return; }       // both arms full

    for (int q = 0; q < 2; ++q) {
        const SeasonSquare& k = m_squares.rink[q];
        if (!k.good || m_tree[q] < 0 || !s.isUp(m_tree[q])) continue;
        if (st.yday >= 326 && st.yday < 340 && st.hour >= 16.5f && m_count < 0 && m_litYear[q] != seasonYear(f.day) &&
            lengthXZ(f.player - m_switch[q]) < 1.7f) {
            m_offer = SeasonPlay::Switch;
            m_target = q;
            return;
        }
        if (st.between(10.0f, 22.8f) && lengthXZ(f.player - gate(k)) < 2.2f) { m_offer = SeasonPlay::Skate; m_target = q; return; }
    }
    const SeasonCrew& c = s.crew();
    if (c.place >= 0 && !c.walking && c.place != m_ladderPlace && lengthXZ(f.player - c.stand) < 2.1f) {
        m_offer = SeasonPlay::Ladder;
        m_target = c.place;
        return;
    }
    if (m_squares.lunar.good && dragonDances(st.yday, st.hour) && st.close(m_squares.lunar.at, 60.0f)) {
        float yaw;
        const Vec3 at = dragonBearer(m_squares.lunar, st.t, kBearers - 2, yaw);
        if (lengthXZ(at - f.player) < 3.0f) { m_offer = SeasonPlay::Pole; return; }
    }
    if (seasonShare(SeasonSet::Pumpkins, f.day) >= 1.0f && st.yday >= 302 && st.between(16.5f, 21.8f)) {
        for (const Round& r : m_rounds) for (size_t i = 0; i < r.doors.size(); ++i) {
            if (lengthXZ(r.at[i] - f.player) > 1.9f) continue;
            if (std::find(m_asked.begin(), m_asked.end(), r.doors[i]) != m_asked.end()) continue;
            m_offer = SeasonPlay::Treat; m_target = r.doors[i];
            return;
        }
    }
    // Things of the forty metres round him: a seller of firs, snow to take in the hand.
    float best = 1e9f;
    for (float x : { -14.0f, 14.0f }) for (float z : { -14.0f, 14.0f }) {
        const std::vector<int>* cell = st.cell(f.player.x + x, f.player.z + z);
        if (!cell) continue;
        for (int i : *cell) {
            const SeasonPlace& p = all[(size_t)i];
            const float d = lengthXZ(p.pos - f.player);
            if (d > 9.0f) continue;
            if (p.item == SeasonItem::FirLot && m_fir != 1 && st.between(9.0f, 21.0f) && s.isUp(i) && lengthXZ(p.p(.4f, 0, 1.6f) - f.player) < 2.4f) {
                m_offer = SeasonPlay::BuyFir;
                m_target = i;
                return;
            }
            const bool snow = p.item == SeasonItem::KerbRidge || p.item == SeasonItem::SnowFort || p.item == SeasonItem::WallDrift;
            if (!snow || s.ridge() < .3f || !s.isUp(i)) continue;
            const Vec3 l = f.player - p.pos;
            const float along = std::max(0.0f, std::fabs(dot(l, p.right())) - p.size.x), over = dot(l, p.fwd()),
                        away_ = std::sqrt(along * along + over * over);
            if (away_ < 1.5f && away_ < best) { best = away_; m_target = i; }
        }
    }
    if (best < 1e8f) { m_offer = SeasonPlay::Snowball; return; }
    // Open ground with snow on it, in a park: enough for a man.
    if (s.ridge() > .3f && std::fabs(f.player.y) < 1.2f) {
        for (size_t i = 0; i < m_men.size(); ++i)
            if (m_men[i].parts < 3 && lengthXZ(m_men[i].at - f.player) < 2.3f) {
                m_offer = SeasonPlay::Snowman;
                m_making = (int)i;
                return;
            }
        if ((int)m_men.size() >= kMen) return;
        for (const NyBlock* b : m_city->allBlocks()) {
            if (b->zone != NyZone::Park || f.player.x < b->x0 + 2 || f.player.x > b->x1 - 2 || f.player.z < b->z0 + 2 || f.player.z > b->z1 - 2)
                continue;
            const Vec3 at = f.player + ahead(f.yaw) * 1.25f;
            bool room = m_ground.free(at, .55f) && m_ground.line(f.player, at, .3f);
            for (const Man& m : m_men) room = room && lengthXZ(m.at - at) > 1.8f;
            if (room) m_offer = SeasonPlay::Snowman;
            return;
        }
    }
}

// ---- on the ice ------------------------------------------------------------------------------------------------------
void NySeasonsLife::skate(LifeStage& st, float dt) {
    const SeasonLifeFeed& f = st.f;
    const SeasonSquare& q = m_squares.rink[m_target >= 0 && m_target < 2                                                               ? m_target
                                           : lengthXZ(m_ride.pos - m_squares.rink[0].at) < lengthXZ(m_ride.pos - m_squares.rink[1].at) ? 0
                                                                                                                                       : 1];
    // At a low frame rate the same strokes in more steps.
    const int steps = std::max(1, (int)std::ceil(dt / .012f));
    const float h = std::min(dt, .25f) / (float)steps;
    const bool spin = f.held && m_down <= 0 && lengthXZ(m_vel) < 1.6f && m_offer != SeasonPlay::LeaveIce;
    for (int i = 0; i < steps; ++i) {
        float push = std::min(1.0f, lengthXZ(f.move));
        const Vec3 way = push > .05f ? normalizeSafe(Vec3(f.move.x, 0, f.move.z), Vec3(0, 0, 1)) : Vec3();
        if (m_down > 0 || spin) push = 0;
        const float v = lengthXZ(m_vel);
        // Strokes push the more the slower he goes; an edge turns him without costing much.
        m_vel += way * (push * 5.0f * std::max(0.0f, 1.0f - v / 7.2f) * h);
        if (push > 0 && v > .3f) {
            const Vec3 dir = m_vel / v, side = way - dir * dot(way, dir);
            m_vel += side * std::min(1.0f, 9.0f * h / std::max(v, .5f)) * v * .55f * push;
            const float now = lengthXZ(m_vel);
            if (now > v) m_vel *= (v + (now - v) * .2f) / now;
            if (dot(way, dir) < -.5f) m_vel -= dir * std::min(v, 4.5f * h);       // toes in: stop
        }
        m_vel *= std::exp(-(m_down > 0 ? 2.6f : push > 0 ? .10f : .32f) * h);
        m_ride.pos += m_vel * h;
        // The boards. Straight into them hurts; along them only costs a little.
        Vec3  l = inner(q, m_ride.pos), n;
        const float out_ = outside(q, .42f, l, n);
        if (out_ > 0) {
            const Vec3 w = q.p(n.x, 0, n.z) - q.at;
            m_ride.pos -= w * out_;
            const float into = dot(m_vel, w);
            if (into > 0) {
                m_vel -= w * (into * 1.25f);
                if (into > 3.0f && m_down <= 0) {
                    m_down = 2.4f;
                    tell("The boards were there the whole time.");
                }
            }
        }
        // The others go their way as if he were not there, so it is he who gives way.
        for (const SeasonPerson& p : m_scene.people) {
            if (!p.skates) continue;
            const Vec3 d = m_ride.pos - p.body.pos;
            const float a = lengthXZ(d);
            if (a > .62f || a < 1e-4f) continue;
            const Vec3 w(d.x / a, 0, d.z / a);
            m_ride.pos += w * (.62f - a);
            const float hit = -dot(m_vel - ahead(p.body.yaw) * p.body.speed, w);
            if (hit > 0) m_vel += w * hit * .9f;
            if (hit > 3.4f && m_down <= 0) { m_down = 2.4f; tell("\"Sorry! Sorry. Are you all right?\""); }
        }
        l = inner(q, m_ride.pos);
        if (outside(q, .40f, l, n) > 0) m_ride.pos -= (q.p(n.x, 0, n.z) - q.at) * outside(q, .40f, l, n);
    }
    m_ride.pos.y = q.at.y + kIce;
    const float v = lengthXZ(m_vel);
    float turned = 0;
    if (spin) { m_round += dt * 9.0f; m_ride.yaw += dt * 9.0f;
    } else if (v > .25f && m_down <= 0) {
        turned = std::remainder(std::atan2(m_vel.x, m_vel.z) - m_ride.yaw, TWO_PI);
        m_ride.yaw += turned * std::min(1.0f, 10.0f * dt);
    }
    m_ride.yaw = std::remainder(m_ride.yaw, TWO_PI);
    m_ride.speed = v;
    if (m_down > 0) m_down -= dt;
    // Once round the middle, either way.
    const Vec3 l = inner(q, m_ride.pos);
    const float a = std::atan2(l.x, l.z);
    if (lengthXZ(l) > 1.5f) { m_angle += std::remainder(a - m_since, TWO_PI); m_since = a; }
    m_lap += dt;
    if (std::fabs(m_angle) > TWO_PI) {
        char text[96];
        ++m_laps;
        if (m_lap < m_best) { m_best = m_lap; std::snprintf(text, sizeof text, "Round %d in %.1f s, the best so far.", m_laps, m_lap); }
        else std::snprintf(text, sizeof text, "Round %d in %.1f s.", m_laps, m_lap);
        tell(text);
        m_angle = 0; m_lap = 0;
    }
    SeasonPerson& b = m_ride.body;
    b.pose = m_down > 0 ? SeasonPose::Fallen : spin ? SeasonPose::Spin : SeasonPose::Skate;
    b.k = m_down > 0 ? saturate(1.0f - m_down / 2.4f) : 0.0f;
    b.body.travel = std::fmod(b.body.travel + v * dt, 3600.0f);
    b.body.speed = v; b.skates = true;
    b.lean += (clampf(dt > 0 ? turned / std::max(dt, .01f) * v * .045f : 0.0f, -.45f, .45f) - b.lean) * std::min(1.0f, 6.0f * dt);
    if (v > 3.0f && std::fabs(turned) > .05f) st.puff(m_ride.pos + Vec3(0, .05f, 0), m_vel * -.1f + Vec3(0, .5f, 0), .22f, .22f, false, st.clock(.7));
}

// ---- snowballs that fly -------------------------------------------------------------------------------------------------
void NySeasonsLife::balls(LifeStage& st, float dt) {
    const SeasonLifeFeed& f = st.f;
    m_thrown += dt;
    if (m_back >= 0 && (m_back -= dt) < 0) {                 // one comes back, aimed a little wide
        Flake b;
        b.at = m_backFrom + Vec3(0, 1.35f, 0);
        const Vec3 to = f.player + Vec3(.35f * both(m_frame, 3), 1.35f, .35f * both(m_frame, 4)) - b.at;
        const float d = std::max(1.0f, lengthXZ(to)), t = d / 11.0f;
        b.vel = Vec3(to.x / t, to.y / t + 4.9f * t, to.z / t);
        b.mine = false; b.live = true;
        if (d < 30.0f) m_flakes.push_back(b);
    }
    for (size_t i = 0; i < m_flakes.size();) {
        Flake& b = m_flakes[i];
        bool gone = false;
        const int steps = std::max(1, (int)std::ceil(dt / .015f));
        const float h = dt / (float)steps;
        for (int k = 0; k < steps && !gone && b.live; ++k) {
            b.vel.y -= 9.8f * h; b.at += b.vel * h;
            const float y = m_ground.floor(b.at.x, b.at.z, b.at.y + .3f);
            gone = b.at.y < y + .05f || b.at.y < -8.0f || m_ground.blocked(b.at);
            if (b.mine) {
                for (const SeasonPerson& p : m_scene.people) {
                    if (lengthXZ(p.body.pos - b.at) > .42f || b.at.y > p.body.pos.y + 1.9f * p.body.scale || b.at.y < p.body.pos.y) continue;
                    gone = true;
                    if (m_back < 0) {
                        m_back = 1.3f;
                        m_backFrom = p.body.pos;
                        tell(p.child ? "A hit. That was a mistake." : "\"Oh, is that how it is?\"");
                    }
                    break;
                }
            } else if (lengthXZ(b.at - f.player) < .40f && b.at.y > f.player.y && b.at.y < f.player.y + 1.9f) {
                gone = true;
                tell("Right in the ear.");
            }
        }
        if (gone) { b.live = false; b.age = 0; }
        b.age += dt;
        if (!b.live) {                                       // a burst, for less than half a second
            for (int k = 0; k < 5; ++k) {
                const Vec3 d(both((uint32_t)i, 10u + (uint32_t)k), .5f * unit((uint32_t)i, 20u + (uint32_t)k), both((uint32_t)i, 30u + (uint32_t)k));
                st.puff(b.at + d * (1.6f * b.age), d, .12f + .5f * b.age, .55f * (1.0f - b.age / .45f), false, .2f * (float)k);
            }
        } else st.piece(EventThing::Snowball, b.at);
        if (b.age > (b.live ? 6.0f : .45f)) { m_flakes[i] = m_flakes.back(); m_flakes.pop_back(); }
        else ++i;
    }
}

// ---- the key --------------------------------------------------------------------------------------------------------------
void NySeasonsLife::play(NySeasons& s, LifeStage& st, float dt) {
    const SeasonLifeFeed& f = st.f;
    const int year = seasonYear(f.day);
    if (m_leave) { m_leave = false; m_ride = SeasonRide{}; m_down = 0; }
    if (m_count >= 0) {                                      // the count, whoever threw the switch
        const int was = (int)std::ceil(m_count);
        m_count -= dt;
        static const char* const said[6] = { "", "One...", "Two...", "Three...", "Four...", "Five..." };
        const int now = (int)std::ceil(m_count);
        if (now < was && now > 0 && now < 6) tell(said[now]);
        if (m_count <= 0) {
            m_count = -1;
            m_lit = 0;
            m_litYear[m_litSquare] = year;
            s.force(m_lights[m_litSquare], true);
            m_forcedLights |= 1 << m_litSquare;
            tell("The tree is lit.");
        }
    }
    m_lit = std::min(m_lit + dt, 1e6f);
    // The evening it is due nobody waits for him.
    if (st.yday == 339 && st.hour >= 18.5f && st.hour < 20.0f && m_count < 0) for (int q = 0; q < 2; ++q)
        if (m_lights[q] >= 0 && m_litYear[q] != year && st.close(m_squares.rink[q].at, 120.0f)) { m_count = 5.99f; m_litSquare = q; break; }
    if (m_forcedLights && seasonShare(SeasonSet::Holiday, f.day) <= 0.0f) { for (int q = 0; q < 2; ++q) s.release(m_lights[q]); m_forcedLights = 0; }

    if (m_snowball && s.ridge() < .1f) m_snowball = false;   // it has melted in his hand
    choose(s, st);
    SeasonPerson& me = m_ride.body;
    auto holds = [&](SeasonPose p) {
        m_ride.on = m_ride.holds = true;
        m_ride.pos = f.player;
        m_ride.yaw = f.yaw;
        m_ride.speed = 0;
        me = SeasonPerson{};
        me.pose = p;
        me.k = 0;
        m_since = 0;
    };
    if (m_settle && m_forcedLights) for (int q = 0; q < 2; ++q) if (m_forcedLights & 1 << q) s.force(m_lights[q], true);         // out of a save
    const bool working = m_ride.on && m_ride.holds;

    if (f.press && !working) switch (m_offer) {
    case SeasonPlay::Skate:
        if (f.cash < kSkates) { tell("Six dollars. You have not got six dollars."); break; }
        m_money -= kSkates;
        m_ride = SeasonRide{};
        m_ride.on = true;
        m_ride.pos = m_squares.rink[m_target].p(-m_squares.rink[m_target].hx + 1.0f, kIce, 0);
        m_ride.yaw = m_squares.rink[m_target].yaw + HALF_PI;
        me.pose = SeasonPose::Skate;
        m_vel = Vec3(); m_down = m_angle = m_lap = 0; m_since = -HALF_PI;
        tell("Push off with the stick. Hold F standing still to spin.");
        break;
    case SeasonPlay::LeaveIce:
        m_ride.pos = gate(m_squares.rink[m_target]); m_ride.speed = 0; m_vel = Vec3();
        m_leave = true;
        break;
    case SeasonPlay::Pole:
        m_ride = SeasonRide{};
        m_ride.on = true;
        me.pose = SeasonPose::Pole;
        me.hand = SeasonThing::DragonPole;
        m_since = 0;
        tell("Follow the pearl.");
        break;
    case SeasonPlay::LeavePole: {
        const Vec3 side = Vec3(std::cos(m_ride.yaw), 0, -std::sin(m_ride.yaw));
        Vec3 to = m_ride.pos - side * 1.2f;
        if (m_ground.free(to, .3f)) m_ride.pos = to;
        m_leave = true;
        break;
    }
    case SeasonPlay::BuyFir: {
        if (f.cash < kFir) { tell("Forty-five for a middling one. You have not got that."); break; }
        m_money -= kFir; m_fir = 1; m_firTo = -1;
        if (f.hasHome && lengthXZ(f.home - f.player) < 900.0f) { m_firAt = f.home; tell("Seven feet of fir. It goes home, before the door."); break; }
        // No home to take it to: somebody a few streets on would like it brought.
        float best = 1e9f;
        const std::vector<SeasonPlace>& all = s.places();
        for (size_t i = 0; i < all.size(); ++i) {
            if (all[i].item != SeasonItem::StoopFirs || s.isUp((int)i)) continue;
            const float d = lengthXZ(all[i].pos - f.player), off = std::fabs(d - 150.0f);
            const Vec3 at = all[i].p(0, 0, 2.6f);
            if (d > 50.0f && off < best && m_ground.free(at, .35f)) { best = off; m_firTo = (int)i; m_firAt = at; }
        }
        if (m_firTo < 0)
            for (size_t i = 0; i < all.size(); ++i)
                if (all[i].item == SeasonItem::StoopFirs) {
                    const float d = lengthXZ(all[i].pos - f.player), off = std::fabs(d - 150.0f);
                    if (d > 50.0f && off < best) {
                        best = off;
                        m_firTo = (int)i;
                        m_firAt = all[i].p(0, 0, 2.6f);
                    }
                }
        if (m_firTo < 0) { m_fir = 0; m_money += kFir; tell("Nobody wants one today."); break; }
        tell("An old neighbour has ordered this one. Carry it to the marked door; they pay seventy.");
        break;
    }
    case SeasonPlay::SetFir:
        holds(SeasonPose::Pat); me.aim = Vec3(0, .5f, .5f);
        if (m_firTo >= 0) { s.force(m_firTo, true); m_money += kPaid; m_fir = 0; tell("\"Lovely. Bit crooked. So am I.\" Seventy dollars."); }
        else { m_fir = 2; m_firAt = f.player + ahead(f.yaw) * 1.1f; tell("It stands. More or less upright."); }
        break;
    case SeasonPlay::Switch: holds(SeasonPose::Lever); m_count = 5.99f; m_litSquare = m_target; break;
    case SeasonPlay::Treat: {
        holds(SeasonPose::Knock);
        m_asked.push_back(m_target);
        const uint32_t h = mix((uint32_t)m_target, (uint32_t)f.day);
        if (unit(h, 1) < .82f) { ++m_sweets; tell(sweet(mix(h, 2))); if (m_sweets == 10) tell("Ten doors. Your teeth can feel it."); }
        else tell("Nobody comes. A curtain moves.");
        break;
    }
    case SeasonPlay::Snowball:
        if (!m_snowball) { m_snowball = true; holds(SeasonPose::Scoop); }
        else { m_snowball = false; holds(SeasonPose::Throw); me.hand = SeasonThing::Count; m_thrown = 0; }
        break;
    default: break;
    }

    // ---- while it lasts ----
    if (m_ride.on && !m_ride.holds && !m_leave) {
        if (!f.afoot) m_ride = SeasonRide{};                 // somebody has knocked him over: that comes first
        else if (me.pose == SeasonPose::Pole) {
            m_since += dt;
            if (!dragonDances(st.yday, st.hour)) m_leave = true;
            else {
                float yaw, travel;
                const Vec3 to = dragonBearer(m_squares.lunar, st.t, kBearers - 2, yaw, &travel);
                m_ride.pos = m_since < .8f ? lerp(f.player, to, std::min(1.0f, dt * 6.0f + m_since)) : to;
                m_ride.yaw = yaw; m_ride.speed = 1.45f;
                LifeStage::walks(me, travel, 1.45f);
                me.aim = Vec3(0, 2.18f + .26f * std::sin((float)std::fmod(st.t * 2.1, TWO_PI) - .75f * (float)(kBearers - 2)), 0);
            }
        } else {
            const bool open = st.between(9.9f, 23.0f);
            if (!open) {
                const SeasonSquare& q =
                    m_squares.rink[lengthXZ(m_ride.pos - m_squares.rink[0].at) < lengthXZ(m_ride.pos - m_squares.rink[1].at) ? 0 : 1];
                m_ride.pos = gate(q);
                m_leave = true;
                tell("The rink closes. Everybody off.");
            } else skate(st, dt);
        }
    }
    if (m_ride.on && m_ride.holds) {
        m_since += dt;
        const float lasts = me.pose == SeasonPose::Scoop   ? .9f
                            : me.pose == SeasonPose::Throw ? .85f
                            : me.pose == SeasonPose::Lever ? 1.4f
                            : me.pose == SeasonPose::Knock ? 1.2f
                                                           : 1.5f;
        if (m_work == SeasonPlay::None) me.k = saturate(m_since / lasts);
        if (me.pose == SeasonPose::Throw && m_thrown < 1e8f && m_since >= .5f && m_since - dt < .5f) {
            Flake b;
            b.at = f.player + Vec3(0, 1.62f, 0) + ahead(f.yaw) * .45f;
            b.vel = normalizeSafe(f.aim + Vec3(0, .16f, 0), ahead(f.yaw)) * 15.0f;
            b.live = true;
            m_flakes.push_back(b);
        }
        if (!f.afoot || (m_work == SeasonPlay::None ? m_since > lasts : !f.held)) { m_ride = SeasonRide{}; m_work = SeasonPlay::None; }
    }
    // Two things go on for as long as he holds the key.
    if (f.press && !m_ride.on && m_offer == SeasonPlay::Snowman) {
        if (m_making < 0) {
            Man m;
            m.at = f.player + ahead(f.yaw) * 1.25f;
            m.at.y = m_ground.floor(m.at.x, m.at.z, f.player.y + .4f);
            m.yaw = f.yaw + PI; m.seed = mix((uint32_t)std::fmod(f.seconds * 16.0, 4e9), 9); m.size = .9f + .25f * unit(m.seed, 1);
            m_men.push_back(m);
            m_making = (int)m_men.size() - 1;
        }
        m_work = SeasonPlay::Snowman; m_target = m_making;
        const Vec3 d = m_men[(size_t)m_making].at - f.player;
        holds(SeasonPose::Roll);
        m_ride.yaw = std::atan2(d.x, d.z);
        m_ladder = (float)m_making;
    } else if (f.press && !m_ride.on && m_offer == SeasonPlay::Ladder) {
        m_work = SeasonPlay::Ladder;
        const Vec3 d = s.crew().stand - f.player;
        m_ladderPlace = -1 - m_target;                       // begun, not done
        holds(SeasonPose::Steady);
        m_ride.yaw = std::atan2(d.x, d.z);
        m_ladder = 0;
    }
    if (m_work == SeasonPlay::Snowman && (size_t)m_ladder < m_men.size()) {
        Man& m = m_men[(size_t)m_ladder];
        me.pose = m.grow < .65f ? SeasonPose::Roll : SeasonPose::Pat;
        m.grow += dt / kBuild;
        me.k = std::min(1.0f, m.grow / .65f);
        me.aim = Vec3(0, m.parts == 0 ? .4f : m.parts == 1 ? .9f : 1.35f, .75f);
        if (m.grow >= 1.0f) {
            m.grow = 0;
            if (++m.parts == 3) {
                static const char* const names[4] = { "It looks like somebody you know.", "A carrot, two coals and a good deal of dignity.",
                                                      "It leans a little. So would you.", "The best one in the park. The only one, but still." };
                tell(names[mix(m.seed, 2) & 3u]);
                m_ride = SeasonRide{}; m_work = SeasonPlay::None;
            }
        }
    } else if (m_work == SeasonPlay::Ladder) {
        const SeasonCrew& c = s.crew();
        m_ladder += dt;
        if (c.place < 0 || c.walking || c.place != -1 - m_ladderPlace) {
            m_ride = SeasonRide{};
            m_work = SeasonPlay::None;
        } // they were done before him
        else if (m_ladder > 4.5f) {
            m_ladderPlace = c.place;
            m_money += 8;
            m_ride = SeasonRide{};
            m_work = SeasonPlay::None;
            tell("\"Steady hands. Here, get yourself something hot.\" Eight dollars.");
        }
    }
    balls(st, dt);

    // ---- what he has left standing ----
    for (size_t i = 0; i < m_men.size();) {
        Man& m = m_men[i];
        // Without snow round him he goes in half a day.
        if (s.ridge() < .12f) m.melt += dt / std::max(f.hourSeconds, 1.0f) / 12.0f;
        if (m.melt >= 1.0f && !st.sees(m.at)) { m_men[i] = m_men.back(); m_men.pop_back(); continue; }
        if (st.close(m.at, 90.0f)) {
            const float e = m.size * (1.0f - .55f * std::min(m.melt, 1.0f));
            auto up = [&](int k) { return m.at + Vec3(0, k == 0 ? 0.0f : k == 1 ? .80f * e : 1.36f * e, 0); };
            static const EventThing part[3] = { EventThing::SnowBig, EventThing::SnowMid, EventThing::SnowHead };
            const int making = m.parts < 3 && m.grow > 0 && !(m_ride.on && me.pose == SeasonPose::Roll) ? 1 : 0;
            for (int k = 0; k < m.parts + making; ++k) st.piece(part[k], up(k), m.yaw, e * (k == m.parts ? std::max(.3f, m.grow) : 1.0f));
            if (m.parts == 3 && m.melt < .6f)
                st.thing(unit(m.seed, 5) < .5f ? SeasonThing::BobbleHat : SeasonThing::RedCap, up(2) + Vec3(0, .33f * e, 0), m.yaw, 1.15f * e);
            if (m.parts > 0) st.solid(m.at + Vec3(0, .6f * e, 0), Vec3(.42f, .6f * e, .42f) * 1.0f);
        }
        ++i;
    }
    if (m_fir == 2) {
        if (seasonShare(SeasonSet::Holiday, f.day) <= 0.0f && !st.sees(m_firAt, 1.5f)) m_fir = 0;
        else if (st.close(m_firAt, 110.0f)) {
            st.thing(SeasonThing::HomeFir, m_firAt, 0);
            st.solid(m_firAt + Vec3(0, .8f, 0), Vec3(.35f, .8f, .35f));
            if (!st.between(8.0f, 16.0f)) st.light(m_firAt + Vec3(0, 1.4f, .5f), Vec3(1, .75f, .45f), 2.0f, 7.0f);
        }
    }
    if (m_fir == 1 && !m_ride.on)
        st.thing(SeasonThing::FirNetted,
                 matFromQuatPos(Quat::rotY(f.yaw) * Quat::rotX(-.10f),
                                f.player + Vec3(0, 1.62f, 0) + Vec3(std::cos(f.yaw), 0, -std::sin(f.yaw)) * .22f + ahead(f.yaw) * .1f));
    m_ride.body.body.pos = m_ride.pos; m_ride.body.body.yaw = m_ride.yaw;
}

// ---- the save ----------------------------------------------------------------------------------------------------------------
std::string NySeasonsLife::save() const {
    std::ostringstream o;
    o << "seasons 1 " << m_laps << ' ' << m_sweets << ' ' << m_fir << ' ' << m_firTo << ' ' << m_firAt.x << ' ' << m_firAt.y << ' ' << m_firAt.z
      << ' ' << m_litYear[0] << ' ' << m_litYear[1] << ' ' << m_forcedLights << ' ' << (m_best < 1e8f ? m_best : 0.0f) << ' ' << m_men.size();
    for (const Man& m : m_men)
        o << ' ' << m.at.x << ' ' << m.at.y << ' ' << m.at.z << ' ' << m.yaw << ' ' << m.size << ' ' << m.parts << ' ' << m.melt << ' ' << m.seed;
    return o.str();
}
bool NySeasonsLife::load(const std::string& text) {
    std::istringstream i(text);
    std::string word;
    int version = 0, laps_ = 0, sweets_ = 0, fir = 0, to = -1, y0 = -1, y1 = -1, lit = 0;
    size_t n = 0;
    Vec3 at;
    float best = 0;
    if (!(i >> word >> version >> laps_ >> sweets_ >> fir >> to >> at.x >> at.y >> at.z >> y0 >> y1 >> lit >> best >> n) || word != "seasons" ||
        version != 1 || n > (size_t)kMen || fir < 0 || fir > 2)
        return false;
    std::vector<Man> men(n);
    for (Man& m : men)
        if (!(i >> m.at.x >> m.at.y >> m.at.z >> m.yaw >> m.size >> m.parts >> m.melt >> m.seed) || m.parts < 0 || m.parts > 3) return false;
    m_laps = laps_;
    m_sweets = sweets_;
    m_fir = fir;
    m_firTo = to;
    m_firAt = at;
    m_litYear[0] = y0;
    m_litYear[1] = y1;
    m_forcedLights = lit & 3;
    m_best = best > 0 ? best : 1e9f;
    m_men = std::move(men);
    m_ride = m_shown = SeasonRide{}; m_flakes.clear(); m_snowball = false; m_count = -1;
    return true;
}

} // namespace pm
