// ShoreRidesStalls.cpp - see ShoreRidesStalls.h.
#include "ShoreRidesStalls.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
using namespace nyshore;
int shoreTickets(int prize) {
    static const int n[4] = { 2, 15, 40, 120 };
    return n[std::clamp(prize, 0, 3)];
}    // one for turning up

namespace {
constexpr float kG = 9.81f;
const Vec3 kUpY(0, 1, 0);
using Shot = ShoreScene::Shot;

// Holding the button winds the arm up; it tires if held for ever.
struct Arm {
    float held = 0;
    bool was = false;
    // True on the step it lets go; `power` is 0..1 then.
    bool step(bool down, float& power) {
        const bool go = was && !down;
        power = strength();
        held = down ? held + ShoreStall::kStep : 0;
        was = down;
        return go && power > .04f;
    }
    float strength() const { return held < 1.1f ? held / 1.1f : std::max(.35f, 1 - .5f * (held - 1.1f)); }
};
// The hand is below the eye and to the right of it, which is -x here.
Vec3 handAt(const Vec3& eye, const Vec3& dir) { return eye + Vec3(-.17f, -.20f, 0) + dir * .38f; }
Mat4 placed(Stall s, const Vec3& local, float pitch = 0, float roll = 0) {
    const float a = stallAt(s).yaw;
    // Rows: right, up, forward, place.
    const Vec3 f0(std::sin(a), 0, std::cos(a)), r0 = cross(kUpY, f0);
    const Vec3 f = f0 * std::cos(pitch) + kUpY * std::sin(pitch), u0 = cross(f, r0), r = r0 * std::cos(roll) + u0 * std::sin(roll), u = cross(f, r),
               p = stallPoint(s, local);
    Mat4 m = Mat4::identity();
    const Vec3 row[4] = { r, u, f, p };
    for (int k = 0; k < 4; ++k) {
        m.m[k][0] = row[k].x;
        m.m[k][1] = row[k].y;
        m.m[k][2] = row[k].z;
    }
    return m;
}

// ================================ Ring o Roses ================================
class Rings : public ShoreStall {
    struct One {
        Vec3 at, v;
        float wobble = 0;
        int peg = -1;
        bool rest = false;
    };
    std::vector<One> m_ring;
    Arm m_arm;
    int m_left = 5;
    float m_wait = 0;

public:
    Rings() { m_game = Stall::Rings; }
    void tick(const ShoreAim& a) override {
        float power;
        if (m_arm.step(a.held && m_left > 0, power)) {
            const Vec3 way = normalize(a.dir + kUpY * .42f);
            m_ring.push_back({ handAt(m_eye, a.dir), way * (2.0f + 3.6f * power) });
            --m_left;
            m_cue = ShoreCue::Throw;
        }
        bool flying = false;
        for (One& r : m_ring)
            if (!r.rest) {
                fly(r);
                flying = flying || !r.rest;
            }
        if (m_left == 0 && !flying && (m_wait += kStep) > 1.0f) end(std::min(3, m_score));
    }
    void fly(One& r) {
        const float before = r.at.y;
        r.v.y -= kG * kStep;
        r.at += r.v * kStep;
        r.wobble *= 1 - 1.5f * kStep;
        for (int i = 0; i < kPegs && r.v.y < 0; ++i) {
            const Vec3 p = peg(i);
            if (before < p.y || r.at.y >= p.y) continue;
            const float off = lengthXZ(r.at - p);
            if (off < kRingR - kNeckR) {    // over the neck: it is his
                bool taken = false;
                for (const One& o : m_ring) taken = taken || o.peg == i;
                r.at = p - kUpY * (.10f - (taken ? .02f : 0));
                r.peg = i;
                r.rest = true;
                r.wobble = 0;
                ++m_score;
                m_cue = ShoreCue::Ring;
                return;
            }
            if (off < kRingR + kNeckR) {    // on the rim: it rattles off to the outer side
                const Vec3 out = normalizeSafe(Vec3(r.at.x - p.x, 0, r.at.z - p.z), Vec3(0, 0, 1));
                r.v = Vec3(r.v.x * .35f, .75f, r.v.z * .35f) + out * .55f;
                r.wobble = .7f;
                r.at.y = p.y + .004f;
                m_cue = ShoreCue::Clatter;
                return;
            }
        }
        const float table = .74f + .17f * std::max(0.0f, -1.5f - r.at.z);    // the slanting boards the bottles stand on
        if (r.at.z < -1.4f && r.at.z > -3.3f && r.at.y < table) {
            r.at.y = table;
            r.rest = true;
            m_cue = ShoreCue::Clatter;
        }
        if (r.at.y < .06f || r.at.z < -kStallDeep + .1f) {
            r.rest = true;
            r.at.y = std::max(r.at.y, .06f);
        }
    }
    void show(double, ShoreScene& s) const override {
        for (const One& r : m_ring) s.flying.push_back({ Shot::Ring, placed(m_game, r.at, r.wobble * std::sin(40 * r.at.y), .05f) });
        if (m_left > 0 && !m_over)
            s.flying.push_back(
                { Shot::Ring, placed(m_game, m_eye + Vec3(-.20f, -.30f - .06f * m_arm.strength(), -.45f + .18f * m_arm.strength()), .3f) });
    }
    void line(char* out, int n) const override {
        std::snprintf(out, (size_t)n, "%d on, %d rings left. One is a small prize, three the big one", m_score, m_left);
    }
    float meter() const override { return m_arm.strength(); }
};

// ================================== Dead Eye ==================================
class Gallery : public ShoreStall {
    uint32_t m_down = 0;
    int m_pellets = 14, m_hits = 0;
    float m_time = 40, m_load = 0, m_kick = 0, m_wait = 0;
    bool m_was = false;
    Vec3 m_dir{ 0, 0, -1 };
    Vec3 gun() const { return m_eye + Vec3(-.05f, -.11f, -.30f); }

public:
    static constexpr int kWin = 200;
    Gallery() { m_game = Stall::Gallery; }
    void tick(const ShoreAim& a) override {
        m_kick = std::max(0.0f, m_kick - 5 * kStep);
        m_load = std::max(0.0f, m_load - kStep);
        m_dir = normalize(a.dir + kUpY * (.05f * m_kick));
        for (int i = 0; i < kDucks; ++i)
            if (!duckShown(a.t, i)) m_down &= ~(1u << i);    // stood up again behind the waves
        if (m_pellets > 0 && m_time > 0) m_time -= kStep;
        if (a.held && !m_was && m_load <= 0 && m_pellets > 0 && m_time > 0) {
            --m_pellets;
            m_load = .38f;
            m_kick = 1;
            m_cue = ShoreCue::Shot;
            for (int i = 0; i < kDucks; ++i) {    // the front chain is in the way of those behind
                if (!duckShown(a.t, i) || m_down >> i & 1) continue;
                const Vec3 d = duck(a.t, i);
                if (a.dir.z > -.1f) break;
                const Vec3 p = m_eye + a.dir * ((d.z - m_eye.z) / a.dir.z);
                if (std::hypot(p.x - d.x, p.y - d.y) > duckR(i)) continue;
                m_down |= 1u << i;
                m_score += duckWorth(i);
                ++m_hits;
                m_cue = ShoreCue::Tin;
                break;
            }
        }
        m_was = a.held;
        if ((m_pellets == 0 || m_time <= 0) && (m_wait += kStep) > .9f) end(m_score >= 340 ? 3 : m_score >= 260 ? 2 : m_score >= kWin ? 1 : 0);
    }
    void show(double, ShoreScene& s) const override {
        s.duckDown = m_down;
        s.gun = 0;
        s.gunAt = stallPoint(m_game, gun());
        s.gunDir = stallWay(m_game, m_dir);
    }
    void line(char* out, int n) const override {
        std::snprintf(out, (size_t)n, "%d points, %d pellets, %d seconds. 200 wins, 340 the big one", m_score, m_pellets,
            (int)std::ceil(std::max(0.0f, m_time)));
    }
};

// =================================== Regatta ===================================
class Pistols : public ShoreStall {
    static constexpr int kMine = 2;
    float m_race[kLanes] = {};
    float m_pace[kLanes] = {}, m_nerve[kLanes] = {};
    float m_time = -3, m_jet = 0, m_wait = 0;
    bool m_in = false;
    int m_place = 0;
    Vec3 m_dir{ 0, 0, -1 };
    Vec3 gun() const { return m_eye + Vec3(-.14f, -.24f, -.42f); }

public:
    explicit Pistols(uint32_t seed) {
        m_game = Stall::Pistols;
        m_eye = Vec3(-3.25f + 1.3f * kMine, 1.42f, .50f);    // on the stool of the third lane
        uint32_t h = seed * 2654435761u + 77u;
        for (int i = 0; i < kLanes; ++i) {
            h ^= h << 13;
            h ^= h >> 17;
            h ^= h << 5;
            m_pace[i] = 1.0f / (13.5f + 8.0f * (float)(h >> 8) / 16777216.0f);    // seconds this one needs
            m_nerve[i] = (float)(h & 255) * .0246f;
        }
    }
    void tick(const ShoreAim& a) override {
        m_dir = a.dir;
        m_time += kStep;
        if (m_over || m_time < 0) return;
        m_jet = a.held ? std::min(4.5f, m_jet + 11 * kStep) : std::max(0.0f, m_jet - 14 * kStep);
        // Where the water passes the clown: it leaves at eleven metres a second and falls.
        const Vec3 o = gun() + a.dir * .26f, m = mouth(a.t, kMine);
        const float run = a.dir.z < -.1f ? (m.z - o.z) / a.dir.z : 1e9f, fall = 4.9f * (run / 11) * (run / 11);
        const Vec3 p = o + a.dir * run - kUpY * fall;
        m_in = m_jet > run && std::hypot(p.x - m.x, p.y - m.y) < kMouthR;
        if (m_in) m_race[kMine] = std::min(1.0f, m_race[kMine] + kStep / 11.5f);
        for (int i = 0; i < kLanes; ++i)
            if (i != kMine)    // the others aim well and badly by turns
                m_race[i] = std::min(1.0f, m_race[i] + kStep * m_pace[i] * (1 + .8f * std::sin(1.7f * m_time + m_nerve[i])));
        int first = -1;
        for (int i = 0; i < kLanes; ++i)
            if (m_race[i] >= 1) first = i;
        if (first < 0) return;
        m_place = 1;
        for (int i = 0; i < kLanes; ++i)
            if (i != kMine && m_race[i] >= m_race[kMine]) ++m_place;
        float second = 0;
        for (int i = 0; i < kLanes; ++i)
            if (i != kMine) second = std::max(second, m_race[i]);
        m_score = 7 - m_place;
        m_jet = 0;
        end(m_place == 1 ? (second < .80f ? 3 : 2) : m_place == 2 ? 1 : 0);
    }
    void show(double, ShoreScene& s) const override {
        std::copy(m_race, m_race + kLanes, s.race);
        s.gun = 1;
        s.gunAt = stallPoint(m_game, gun());
        s.gunDir = stallWay(m_game, m_dir);
        s.jet = m_jet;
    }
    void line(char* out, int n) const override {
        if (m_time < 0) std::snprintf(out, (size_t)n, "Water in the clown's mouth. In %d", (int)std::ceil(-m_time));
        else if (m_over) std::snprintf(out, (size_t)n, "Number %d of six home", m_place);
        else std::snprintf(out, (size_t)n, m_in ? "In! Keep it there" : "Aim a little high: water falls");
    }
    float meter() const override { return m_race[kMine]; }
};

// ================================= Milk Round =================================
class Bottles : public ShoreStall {
    struct One {
        Vec3 at, v;
        bool rest = false;
    };
    std::vector<One> m_ball;
    Arm m_arm;
    int m_left = 3;
    uint32_t m_down = 0;
    float m_wait = 0;
    static constexpr float kR = .045f;
    bool standing(int i) const { return !(m_down >> i & 1); }
    // `push`: the way the bottle is sent, so whom it takes along.
    void fell(int i, const Vec3& push, bool hard) {
        if (!standing(i)) return;
        m_down |= 1u << i;
        m_cue = ShoreCue::Tin;
        const int base = i / 6 * 6;
        const Vec3 at = bottle(i);
        for (int j = base; j < base + 6; ++j) {
            const Vec3 d = bottle(j) - at;
            if (standing(j) && hard && std::fabs(d.y) < .01f && std::fabs(d.x) < .14f && push.x * d.x > .28f * std::fabs(d.x))
                fell(j, Vec3(d.x > 0 ? 1.0f : -1.0f, 0, 0), true);
        }
        // Whatever stood on it comes down: each upper bottle rests on the two below.
        for (int k = 3; k < 5; ++k)
            if (!standing(base + k - 3) || !standing(base + k - 2)) fell(base + k, Vec3(), false);
        if (!standing(base + 3) || !standing(base + 4)) fell(base + 5, Vec3(), false);
    }

public:
    Bottles() { m_game = Stall::Bottles; }
    void tick(const ShoreAim& a) override {
        float power;
        if (m_arm.step(a.held && m_left > 0, power)) {
            m_ball.push_back({ handAt(m_eye, a.dir), normalize(a.dir + kUpY * .07f) * (6.0f + 9.0f * power) });
            --m_left;
            m_cue = ShoreCue::Throw;
        }
        bool flying = false;
        for (One& b : m_ball) {
            if (b.rest) continue;
            b.v.y -= kG * kStep;
            b.at += b.v * kStep;
            for (int i = 0; i < kBottles; ++i) {
                if (!standing(i)) continue;
                const Vec3 c = bottle(i);
                Vec3 d = c - b.at;
                if (std::fabs(d.y) > .5f * kBottleHigh + kR * .5f) continue;
                d.y = 0;
                if (length(d) > kR + kBottleR || dot(d, b.v) < 0) continue;
                const Vec3 n = normalizeSafe(d, Vec3(0, 0, -1));
                fell(i, n, length(b.v) > 7.5f);
                b.v = b.v * .80f - n * (.35f * std::max(0.0f, dot(b.v, n)));    // tin gives way, the ball a little
            }
            if (b.at.z < -5.0f) {
                b.at.z = -5.0f;
                b.v = Vec3(b.v.x * .3f, b.v.y, -b.v.z * .12f);
            }    // the cloth at the back
            if (b.at.y < kR) {
                b.at.y = kR;
                b.rest = true;
            }
            flying = flying || !b.rest;
        }
        m_score = 0;
        for (int p = 0; p < 3; ++p) m_score += (m_down >> (6 * p) & 63) == 63;
        if ((m_left == 0 || m_score == 3) && !flying && (m_wait += kStep) > .8f) end(m_score);
    }
    void show(double, ShoreScene& s) const override {
        s.bottlesDown = m_down;
        for (const One& b : m_ball) s.flying.push_back({ Shot::Ball, placed(m_game, b.at, 9 * b.at.z) });
        if (m_left > 0 && !m_over) s.flying.push_back({ Shot::Ball, placed(m_game, m_eye + Vec3(-.22f, -.26f, -.42f + .25f * m_arm.strength())) });
    }
    void line(char* out, int n) const override {
        std::snprintf(out, (size_t)n, "%d pyramids down, %d balls left. All of it must fall", m_score, m_left);
    }
    float meter() const override { return m_arm.strength(); }
};

// ==================================== Swish ====================================
class Hoops : public ShoreStall {
    struct One {
        Vec3 at, v;
        bool rest = false, in = false;
        float spin = 0;
    };
    std::vector<One> m_ball;
    Arm m_arm;
    int m_left = 5;
    float m_wait = 0;
    void bounce(One& b, const Vec3& n, float deep, float keep) {
        b.at += n * deep;
        const float in = dot(b.v, n);
        if (in < 0) {
            b.v -= n * ((1 + keep) * in);
            if (in < -.8f) m_cue = ShoreCue::Bounce;
        }
    }

public:
    Hoops() {
        m_game = Stall::Hoops;
        m_eye = Vec3(-1.1f, 1.66f, nyshore::kStallHand);
    }    // before the right hand hoop
    void tick(const ShoreAim& a) override {
        float power;
        if (m_arm.step(a.held && m_left > 0, power)) {
            m_ball.push_back({ m_eye + Vec3(-.10f, .18f, 0) + a.dir * .40f, normalize(a.dir + kUpY * .62f) * (4.4f + 4.6f * power) });
            --m_left;
            m_cue = ShoreCue::Throw;
        }
        bool flying = false;
        for (One& b : m_ball) {
            if (b.rest) continue;
            const float before = b.at.y;
            b.v.y -= kG * kStep;
            b.at += b.v * kStep;
            b.spin += 6 * kStep;
            for (int i = 0; i < 2; ++i) {
                const Vec3 c = hoop(i);
                const float off = std::hypot(b.at.x - c.x, b.at.z - c.z);
                if (!b.in && before >= c.y && b.at.y < c.y && off < kHoopR) {
                    b.in = true;
                    ++m_score;
                    m_cue = ShoreCue::Net;
                    b.v = b.v * .45f;
                }
                // The iron: the nearest point of its ring.
                const Vec3 flat = normalizeSafe(Vec3(b.at.x - c.x, 0, b.at.z - c.z), Vec3(1, 0, 0)), d = b.at - (c + flat * kHoopR);
                const float run = length(d);
                if (run < kBasketR + .012f && run > 1e-4f) bounce(b, d * (1 / run), kBasketR + .012f - run, b.in ? .05f : .55f);
                // The board behind it.
                const float face = c.z - .33f + kBasketR;
                if (b.at.z < face && b.at.z > face - .25f && std::fabs(b.at.x - c.x) < .65f && std::fabs(b.at.y - c.y - .28f) < .45f)
                    bounce(b, Vec3(0, 0, 1), face - b.at.z, .60f);
            }
            if (b.at.z < -4.4f) bounce(b, Vec3(0, 0, 1), -4.4f - b.at.z, .2f);    // the cage
            if (b.at.y < .34f && b.at.z < -1.0f) {
                b.at.y = .34f;
                b.v.y = std::fabs(b.v.y) * .45f;
                b.v.z += 1.2f * kStep * 60;
                if (b.v.y < .5f) b.rest = true;
            }
            if (b.at.y < kBasketR) {
                b.at.y = kBasketR;
                b.rest = true;
            }
            flying = flying || !b.rest;
        }
        if (m_left == 0 && !flying && (m_wait += kStep) > .7f) end(m_score >= 5 ? 3 : m_score >= 3 ? 2 : m_score >= 2 ? 1 : 0);
    }
    void show(double, ShoreScene& s) const override {
        for (const One& b : m_ball)
            if (!b.rest) s.flying.push_back({ Shot::Hoop, placed(m_game, b.at, b.spin) });
        if (m_left > 0 && !m_over) s.flying.push_back({ Shot::Hoop, placed(m_game, m_eye + Vec3(-.16f, -.28f + .30f * m_arm.strength(), -.52f)) });
    }
    void line(char* out, int n) const override {
        std::snprintf(out, (size_t)n, "%d in, %d balls left. Two win, five of five the big one", m_score, m_left);
    }
    float meter() const override { return m_arm.strength(); }
};

// ================================ Ring the Bell ================================
class Striker : public ShoreStall {
    int m_blows = 3, m_last = -1;
    float m_raise = 0, m_held = 0, m_fall = 0, m_reach = 0, m_puck = 0, m_wait = 0;
    bool m_was = false, m_up = false, m_rang = false;

public:
    static constexpr float kSwing = 1.35f;    // seconds for the mallet up and down again
    Striker() {
        m_game = Stall::Striker;
        m_eye = Vec3(0, 1.66f, 1.5f);
    }
    void tick(const ShoreAim& a) override {
        if (!m_up && m_fall <= 0 && m_blows > 0) {
            if (a.held) {
                m_held += kStep;
                m_raise = .5f - .5f * std::cos(TWO_PI * m_held / kSwing);
            } else if (m_was && m_held > .1f) {
                m_fall = .10f;
                m_reach = m_raise;
                --m_blows;
            }
            m_was = a.held;
        } else if (m_fall > 0) {
            m_raise = m_reach * m_fall / .10f;
            if ((m_fall -= kStep) <= 0) {
                // The whole swing must be in it: the height goes with the square of the speed.
                m_reach = std::min(1.0f, 1.05f * m_reach * m_reach);
                m_up = true;
                m_held = 0;
                m_raise = 0;
                m_rang = false;
                m_wait = 0;
                m_was = a.held;
                m_cue = ShoreCue::Clatter;
            }
        }
        if (m_up) {
            m_wait += kStep;
            const float rise = .25f + .45f * std::sqrt(m_reach), u = m_wait / rise;
            m_puck = u < 2 ? m_reach * (1 - (1 - u) * (1 - u)) : 0;
            if (u >= 1 && !m_rang) {
                m_rang = true;
                m_last = std::min(5, (int)(m_reach * 6));
                if (m_reach >= 1) {
                    ++m_score;
                    m_cue = ShoreCue::Bell;
                }
            }
            if (u > 2.3f) {
                m_up = false;
                m_wait = 0;
                m_was = a.held && m_was;
            }
        } else if (m_blows == 0 && m_fall <= 0 && (m_wait += kStep) > .5f) end(m_score);
    }
    void show(double, ShoreScene& s) const override {
        s.hammer = m_raise;
        s.puck = m_puck;
    }
    void line(char* out, int n) const override {
        static const char* const say[6] = { "Auntie", "Clerk", "Swimmer", "Docker", "Ox", "Legend" };
        std::snprintf(out, (size_t)n, "%s%s%d bells, %d blows left. Let go when the mallet is highest", m_last < 0 ? "" : say[m_last],
            m_last < 0 ? "" : ". ", m_score, m_blows);
    }
    float meter() const override { return m_raise; }
};
}

void ShoreStall::step(const ShoreAim& a, float dt) {
    m_left += std::min(dt, .25f);
    ShoreAim now = a;
    now.dir = normalizeSafe(a.dir, Vec3(0, 0, -1));
    // `a.t` is the end of the frame: the targets move on with every step to it.
    while (m_left >= kStep && !m_over) {
        m_left -= kStep;
        now.t = a.t - (double)m_left;
        tick(now);
    }
}
std::unique_ptr<ShoreStall> ShoreStall::make(Stall s, uint32_t seed) {
    switch (s) {
    case Stall::Rings: return std::make_unique<Rings>();
    case Stall::Gallery: return std::make_unique<Gallery>();
    case Stall::Pistols: return std::make_unique<Pistols>(seed);
    case Stall::Bottles: return std::make_unique<Bottles>();
    case Stall::Hoops: return std::make_unique<Hoops>();
    case Stall::Striker: return std::make_unique<Striker>();
    default: return nullptr;
    }
}
}    // namespace pm
