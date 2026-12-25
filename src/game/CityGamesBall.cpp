// CityGamesBall.cpp - see CityGamesBall.h.
#include "CityGamesBall.h"
#include "../world/NyPlay.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kG = 9.81f, kTube = 0.010f;
void sound(GameSounds* out, GameSound::What w, const Vec3& at, float speed) { if (out && speed > .25f && out->size() < 64) out->push_back({ w, at, saturate(speed / 9.0f) }); }
Vec3 nearestIn(const Vec3& p, const Vec3& c, const Vec3& h) { return Vec3(clampf(p.x, c.x - h.x, c.x + h.x), clampf(p.y, c.y - h.y, c.y + h.y), clampf(p.z, c.z - h.z, c.z + h.z)); }
}

float GameBall::touch(const Vec3& n, float deep, float lively, float grip) {
    pos += n * deep;
    const float in = -dot(vel, n);
    if (in <= 0) return 0;
    // Slow touches do not bounce at all, or it would tremble for ever.
    const float e = in < .35f ? 0.0f : lively;
    const Vec3 arm = n * -r;
    Vec3 slip = vel + cross(spin, arm);
    slip -= n * dot(slip, n);
    vel += n * (in * (1 + e));
    const float s = length(slip);
    if (s > 1e-4f) {
        // A hollow ball: two thirds m r^2, so two fifths of the slip stops it dead, if there is grip enough.
        const float most = grip * in * (1 + e), j = std::min(s * .4f, most);
        const Vec3 kick = slip * (-j / s);
        vel += kick;
        spin += cross(arm, kick) * (1.5f / (r * r));
    }
    return in;
}
void GameBall::fall(float dt, float drag) {
    const float v = length(vel);
    vel += (Vec3(0, -kG, 0) - vel * (drag * v)) * dt;
    pos += vel * dt;
    spin = spin * (1 - .15f * dt);
}

// =================================== the hoops ==================================
std::vector<Hoop> Hoop::find(const std::vector<NewYork::Solid>& solids) {
    // Two thin poles of the park's or the strips' make, on one line, a court's length apart.
    struct Pole { Vec3 foot; bool park; };
    std::vector<Pole> poles;
    for (const NewYork::Solid& s : solids) {
        const bool park = std::fabs(s.half.x - .10f) < .004f && std::fabs(s.half.z - .10f) < .004f && std::fabs(s.half.y - 1.4f) < .02f;
        const bool strip = std::fabs(s.half.x - .08f) < .004f && std::fabs(s.half.z - .08f) < .004f && std::fabs(s.half.y - 1.45f) < .02f;
        if (park || strip) poles.push_back({ Vec3(s.center.x, s.center.y - s.half.y, s.center.z), park });
    }
    std::vector<Hoop> out;
    for (size_t i = 0; i < poles.size(); ++i) {
        const Pole& a = poles[i];
        const Pole* mate = nullptr;
        float best = 40;
        for (size_t k = 0; k < poles.size(); ++k) {
            const Vec3 d = poles[k].foot - a.foot;
            const float l = lengthXZ(d);
            if (k == i || poles[k].park != a.park || l < 9 || l >= best || std::min(std::fabs(d.x), std::fabs(d.z)) > .1f) continue;
            best = l;
            mate = &poles[k];
        }
        if (!mate) continue;
        Hoop h;
        h.out = normalizeSafe(Vec3(mate->foot.x - a.foot.x, 0, mate->foot.z - a.foot.z), Vec3(1, 0, 0));
        h.pole = a.foot;
        h.floor = a.foot.y;
        h.ring = a.foot + h.out * (a.park ? 1.85f : 2.05f) + Vec3(0, 3.05f, 0);
        h.board = a.foot + h.out * (a.park ? 1.5f : 1.7f) + Vec3(0, a.park ? 3.4f : 3.42f, 0);
        h.r = a.park ? .23f : .225f;
        h.halfWide = a.park ? .85f : .90f;
        h.halfHigh = a.park ? .50f : .52f;
        out.push_back(h);
    }
    return out;
}

// ================================== basketball ==================================
namespace { const float kSlow = 4.2f, kFast = 12.6f, kUpward = .94f; }
// Fifty-four degrees up, a shade more from close under; the meter is only the speed.
static float upward(const Vec3& from, const Vec3& to) { return clampf(kUpward + .20f * saturate((3.0f - lengthXZ(to - from)) / 2.4f), .5f, 1.35f); }
Vec3 HoopGame::launch(const Vec3&, const Vec3& way, float power) { return way * lerpf(kSlow, kFast, saturate(power)); }
float HoopGame::ideal(const Vec3& from, const Hoop& h) {
    // The speed that brings it down through the middle: thrown out in the air's drag a few times over.
    const float d = lengthXZ(h.ring - from), up = upward(from, h.ring);
    float lo = 2, hi = 20;
    for (int i = 0; i < 22; ++i) {
        const float v = .5f * (lo + hi);
        GameBall b;
        b.pos = from; b.vel = Vec3(0, std::sin(up), std::cos(up)) * v;
        for (int k = 0; k < 700 && !(b.vel.y < 0 && b.pos.y < h.ring.y); ++k) b.fall(1 / 120.0f, .010f);
        (lengthXZ(b.pos - from) < d || b.pos.y < h.ring.y - .3f ? lo : hi) = v;
    }
    return clampf((.5f * (lo + hi) - kSlow) / (kFast - kSlow), 0.0f, 1.0f);
}
void HoopGame::begin(const Hoop& h, const Vec3& feet) {
    *this = HoopGame();
    hoop = h;
    ball.r = .12f;
    ball.pos = feet + Vec3(0, 1.1f, 0);
}
void HoopGame::miss() {
    if (m_counted) return;
    m_counted = true;
    if (streak > 1) { word = "Streak over"; said = 1.6f; }
    streak = 0;
}
void HoopGame::collide(GameSounds* out) {
    GameBall& b = ball;
    // The ring: the nearest place on its circle.
    const Vec3 flat(b.pos.x - hoop.ring.x, 0, b.pos.z - hoop.ring.z);
    const Vec3 on = hoop.ring + normalizeSafe(flat, hoop.out) * hoop.r;
    Vec3 d = b.pos - on;
    float l = length(d);
    if (l < b.r + kTube && l > 1e-5f) { m_touched = true; sound(out, GameSound::Rim, on, b.touch(d * (1 / l), b.r + kTube - l, .58f, .25f)); }
    // The board, and the arm that holds the ring to it.
    const Vec3 side(std::fabs(hoop.out.z), 0, std::fabs(hoop.out.x)), deep(std::fabs(hoop.out.x), 0, std::fabs(hoop.out.z));
    struct { Vec3 c, h; } box[3] = { { hoop.board, side * hoop.halfWide + Vec3(0, hoop.halfHigh, 0) + deep * .025f },
                                     { hoop.pole + Vec3(0, 1.6f, 0), Vec3(.09f, 1.7f, .09f) },
                                     { (hoop.ring - hoop.out * hoop.r + hoop.board) * .5f, side * .05f + deep * .06f + Vec3(0, .02f, 0) } };
    box[2].c.y = hoop.ring.y;
    for (int i = 0; i < 3; ++i) {
        d = b.pos - nearestIn(b.pos, box[i].c, box[i].h);
        l = length(d);
        if (l < b.r && l > 1e-5f) { m_touched = true; sound(out, i == 1 ? GameSound::Rim : GameSound::Board, b.pos, b.touch(d * (1 / l), b.r - l, .68f, .35f)); }
    }
    if (b.pos.y < hoop.floor + b.r) {
        const float in = b.touch(Vec3(0, 1, 0), hoop.floor + b.r - b.pos.y, .77f, .55f);
        sound(out, GameSound::Bounce, b.pos, in);
        if (hold == Hold::Flying) { hold = Hold::Loose; miss(); }
        if (in < .4f) { b.vel.x *= .9985f; b.vel.z *= .9985f; }
    }
    // The fence round the court: it does not leave, and nobody fetches it from the road.
    const Vec3 far_ = b.pos - (hoop.ring + hoop.out * 6.0f);
    const float along = dot(far_, hoop.out), over = dot(far_, side);
    if (std::fabs(along) > 9.0f && dot(b.vel, hoop.out) * along > 0) { b.touch(hoop.out * -signf(along), 0, .35f, .3f); b.pos -= hoop.out * (along - 9.0f * signf(along)); }
    if (std::fabs(over) > 7.5f && dot(b.vel, side) * over > 0) { b.touch(side * -signf(over), 0, .35f, .3f); b.pos -= side * (over - 7.5f * signf(over)); }
}
void HoopGame::step(GameSounds* out) {
    const float was = ball.pos.y;
    ball.fall(kStep, .010f);
    collide(out);
    const float off = lengthXZ(ball.pos - hoop.ring);
    if (ball.pos.y > hoop.ring.y + .02f) m_over = off < hoop.r + .35f || m_over;
    // Through: down across the ring's level with its middle inside the ring.
    if (was > hoop.ring.y && ball.pos.y <= hoop.ring.y && off < hoop.r && m_over && !m_counted) {
        m_counted = true;
        ++made; ++streak;
        best = std::max(best, streak);
        if (left > 0) round += m_worth;
        word = !m_touched ? "Nothing but net" : m_worth == 3 ? "Three points" : "Good";
        said = 1.6f;
        netSwing = clampf(dot(ball.vel, cross(Vec3(0, 1, 0), hoop.out)) * .4f + .7f, -1.0f, 1.0f);
        sound(out, GameSound::Net, hoop.ring, 5);
    }
    // The cords slow it.
    if (m_counted && off < hoop.r && ball.pos.y < hoop.ring.y && ball.pos.y > hoop.ring.y - .45f) { const float k = 1 - 5.5f * kStep; ball.vel.x *= k; ball.vel.z *= k; if (ball.vel.y < -3) ball.vel.y *= k; }
}
void HoopGame::update(float dt, const Vec3& feet, const Vec3& aim, bool charge, GameSounds* out) {
    if (!(dt > 0)) return;
    dt = std::min(dt, .1f);
    said = std::max(0.0f, said - dt);
    netSwing *= std::exp(-3.2f * dt);
    if (left > 0 && (left -= dt) <= 0) {
        left = 0;
        // A ball in the air when the time is up still counts: the round ends when it lands.
        if (hold != Hold::Flying) ended = round; else left = 1e-3f;
    }
    Vec3 way(aim.x, 0, aim.z);
    way = normalizeSafe(way, -hoop.out);
    const Vec3 right = cross(Vec3(0, 1, 0), way), hand = feet + Vec3(0, 2.05f, 0) + way * .28f;
    const Vec3 to = normalizeSafe(Vec3(hoop.ring.x - hand.x, 0, hoop.ring.z - hand.z), way);
    m_line = std::atan2(dot(way, cross(Vec3(0, 1, 0), to)), dot(way, to));
    m_worth = lengthXZ(hoop.ring - feet) >= 6.25f ? 3 : 2;
    if (hold == Hold::Hand) {
        m_notch = ideal(hand, hoop);
        // Dribbled while he walks, up over the head to throw.
        m_age += dt;
        const float hop = std::fabs(std::sin(m_age * 5.2f)), up = lerpf(ball.r + .02f, .95f, hop);
        const Vec3 low = feet + way * .35f + right * .30f + Vec3(0, up, 0);
        ball.pos = power > 0 || charge ? hand : low;
        ball.vel = ball.spin = Vec3();
        if (charge) power = m_was ? std::min(power + dt * .85f, 1.0f) : .001f;
        else if (m_was && power > .02f) {
            // A true enough aim is helped onto the line; the rest is his own.
            const float help = m_line * (std::fabs(m_line) < .10f ? .75f : .75f * saturate((.22f - std::fabs(m_line)) / .12f));
            const Vec3 dir = normalizeSafe(way * std::cos(help) - right * std::sin(help), way);
            const float upw = upward(hand, hoop.ring);
            ball.pos = hand;
            ball.vel = launch(hand, dir * std::cos(upw) + Vec3(0, std::sin(upw), 0), power);
            ball.spin = right * -9.0f;
            hold = Hold::Flying;
            ++thrown;
            m_over = m_touched = m_counted = false;
            m_left = 0; m_age = 0; power = 0;
        } else power = 0;
        m_was = charge;
        return;
    }
    m_was = charge;
    m_age += dt;
    for (m_left += dt; m_left >= kStep; m_left -= kStep) step(out);
    spinTurn = std::fmod(spinTurn + length(ball.spin) * dt, TWO_PI);
    if (m_counted && ball.vel.y < 0 && ball.pos.y < hoop.ring.y - .5f && hold == Hold::Flying) hold = Hold::Loose;
    const bool finite = std::isfinite(lengthSq(ball.pos) + lengthSq(ball.vel));
    // His again when it comes to him, or when nobody can be bothered to wait for it.
    if (!finite || (hold == Hold::Loose && (lengthXZ(ball.pos - feet) < .95f && ball.pos.y < feet.y + 2.1f)) || m_age > (left > 0 ? 4.5f : 7.0f)) {
        if (!m_counted) miss();
        hold = Hold::Hand;
        m_age = 0; power = 0;
    }
}

// =================================== handball ===================================
using namespace nyplay;
void HandballGame::begin(const Vec3& feet) {
    *this = HandballGame();
    ball.r = .029f;
    m_feet = feet;
    ball.pos = feet + Vec3(.2f, 1.1f, 0);
}
void HandballGame::dead(const char* why) {
    if (hold != Hold::Rally) return;
    hold = Hold::Dead;
    word = why; said = 2.2f;
    m_age = 0;
}
void HandballGame::step(GameSounds* out) {
    GameBall& b = ball;
    const Vec3 was = b.pos;
    b.fall(kStep, .016f);
    // The wall is .32 thick and there is no going through: by where it was, not where it is.
    const float face = kWallX - .16f - b.r;
    if (was.x <= face && b.pos.x > face && b.pos.y < kDeckY + kWallHigh && std::fabs(b.pos.z - kWallZ) < kWallHalf) {
        const float low = b.pos.y - kDeckY;
        const float in = b.touch(Vec3(-1, 0, 0), b.pos.x - face, .80f, .3f);
        sound(out, GameSound::Wall, b.pos, in);
        if (hold == Hold::Rally) {
            if (!m_toWall) dead("Twice on the wall");
            else {
                m_toWall = false; bounces = 0;
                ++rally;
                score += low < .6f ? 3 : low < 1.3f ? 2 : 1;
                best = std::max(best, rally);
                if (low < .6f) { word = "Killer"; said = .9f; }
            }
        }
    } else if (b.pos.x > face + .05f && was.x <= face + .05f) dead("Over the wall");
    if (b.pos.y < kDeckY + b.r) {
        sound(out, GameSound::Bounce, b.pos, b.touch(Vec3(0, 1, 0), kDeckY + b.r - b.pos.y, .74f, .5f));
        if (hold == Hold::Rally && std::fabs(b.vel.y) > .3f) {
            if (m_toWall) dead("Short of the wall");
            else if (++bounces == 1 && (std::fabs(b.pos.z - kWallZ) > kWallHalf || b.pos.x < kWallX - kWallCourt)) dead("Out");
            else if (bounces > 1) dead("Twice on the ground");
        }
    }
    // The rails: the river keeps nothing.
    const float z0 = kPierZ - kPierHalf + .4f, z1 = kPierZ - 1.0f;
    if (b.pos.z < z0) b.touch(Vec3(0, 0, 1), z0 - b.pos.z, .4f, .3f);
    if (b.pos.z > z1) b.touch(Vec3(0, 0, -1), b.pos.z - z1, .4f, .3f);
    if (b.pos.x < kWallX - 16) b.touch(Vec3(1, 0, 0), kWallX - 16 - b.pos.x, .4f, .3f);
    if (b.pos.x > kWallX + 8) b.touch(Vec3(-1, 0, 0), b.pos.x - kWallX - 8, .4f, .3f);
}
void HandballGame::update(float dt, const Vec3& feet, const Vec3& aim, bool strike, GameSounds* out) {
    if (!(dt > 0)) return;
    dt = std::min(dt, .1f);
    said = std::max(0.0f, said - dt);
    m_feet = feet;
    const bool hit = strike && !m_was;
    m_was = strike;
    m_age += dt;
    const Vec3 dir = normalizeSafe(aim, Vec3(1, 0, 0)), flat = normalizeSafe(Vec3(dir.x, 0, dir.z), Vec3(1, 0, 0));
    const Vec3 right = cross(Vec3(0, 1, 0), flat), shoulder = feet + Vec3(0, 1.15f, 0);
    if (hold == Hold::Hand) {
        ball.pos = shoulder + flat * .35f + right * .28f;
        ball.vel = ball.spin = Vec3();
        reach = true;
    } else {
        for (m_left += dt; m_left >= kStep; m_left -= kStep) step(out);
        spinTurn = std::fmod(spinTurn + length(ball.spin) * dt, TWO_PI);
        // An arm and a stride: he has to get there, but not to the inch.
        const Vec3 d = ball.pos - shoulder;
        reach = hold == Hold::Rally && !m_toWall && lengthXZ(d) < 1.55f && std::fabs(d.y) < 1.25f;
    }
    if (hit && reach) {
        // Where he looks on the wall, by the arc that gets there: slower when high, flat and fast when low.
        const float far_ = std::max(kWallX - .16f - ball.pos.x, 1.0f), run = far_ / std::max(dir.x, .35f);
        Vec3 at = ball.pos + Vec3(dir.x, dir.y, dir.z) * run;
        at.x = kWallX - .16f;
        at.y = clampf(at.y + .35f, kDeckY + .25f, kDeckY + kWallHigh - .4f);
        const float speed = lerpf(15.5f, 11.0f, saturate((at.y - kDeckY) / 3.5f)), time = lengthXZ(at - ball.pos) / speed;
        ball.vel = Vec3((at.x - ball.pos.x) / time, (at.y - ball.pos.y) / time + .5f * kG * time, (at.z - ball.pos.z) / time) * (1 + .016f * .5f * lengthXZ(at - ball.pos));
        ball.spin = Vec3();
        if (hold == Hold::Hand) { rally = 0; score = 0; }
        hold = Hold::Rally;
        m_toWall = true;
        sound(out, GameSound::Bounce, ball.pos, 7);
    }
    const bool finite = std::isfinite(lengthSq(ball.pos) + lengthSq(ball.vel));
    if ((hold == Hold::Dead && m_age > 1.5f) || !finite) { hold = Hold::Hand; m_left = 0; }
    if (hold == Hold::Rally) { if (lengthSq(ball.vel) < .05f) dead("Dead ball"); m_age = 0; }
}
} // namespace pm
