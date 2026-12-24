// CityGamesPool.cpp - see CityGamesPool.h.
#include "CityGamesPool.h"
#include <cmath>

namespace pm {
namespace {
constexpr float kG = 9.81f, kSlide = 0.20f, kRoll = 0.010f, kSpinStop = 0.044f, R = PoolTable::kR;
// The cushions' noses, from mouth to mouth; a ball may roll along one into a pocket's jaw.
constexpr float kCorner = 0.088f, kMiddle = 0.066f;                // how much of each side the mouths take
struct Nose { Vec3 a, b; };
const Nose kNose[6] = {
    { Vec3(-PoolTable::kHalfX + kCorner, 0, PoolTable::kHalfZ), Vec3(-kMiddle, 0, PoolTable::kHalfZ) },
    { Vec3(kMiddle, 0, PoolTable::kHalfZ), Vec3(PoolTable::kHalfX - kCorner, 0, PoolTable::kHalfZ) },
    { Vec3(-PoolTable::kHalfX + kCorner, 0, -PoolTable::kHalfZ), Vec3(-kMiddle, 0, -PoolTable::kHalfZ) },
    { Vec3(kMiddle, 0, -PoolTable::kHalfZ), Vec3(PoolTable::kHalfX - kCorner, 0, -PoolTable::kHalfZ) },
    { Vec3(PoolTable::kHalfX, 0, -PoolTable::kHalfZ + kCorner), Vec3(PoolTable::kHalfX, 0, PoolTable::kHalfZ - kCorner) },
    { Vec3(-PoolTable::kHalfX, 0, -PoolTable::kHalfZ + kCorner), Vec3(-PoolTable::kHalfX, 0, PoolTable::kHalfZ - kCorner) } };
Vec3 on(const Nose& n, const Vec3& p) { const Vec3 d = n.b - n.a; return n.a + d * clampf(dot(p - n.a, d) / dot(d, d), 0.0f, 1.0f); }
uint32_t roll(uint32_t& s) { s = s * 1664525u + 1013904223u; return s >> 8; }
float chance(uint32_t& s) { return (float)(roll(s) & 0xFFFF) / 65535.0f; }
bool ofGroup(int ball, int g) { return g == 1 ? ball > 0 && ball < 8 : ball > 8; }
}

const Vec3& PoolTable::pocket(int i) {
    static const Vec3 p[6] = { Vec3(-kHalfX - .022f, 0, -kHalfZ - .022f), Vec3(0, 0, -kHalfZ - .040f), Vec3(kHalfX + .022f, 0, -kHalfZ - .022f),
                               Vec3(-kHalfX - .022f, 0, kHalfZ + .022f), Vec3(0, 0, kHalfZ + .040f), Vec3(kHalfX + .022f, 0, kHalfZ + .022f) };
    return p[i];
}
float PoolTable::mouth(int i) { return i == 1 || i == 4 ? .054f : .062f; }

void PoolTable::rack(uint32_t seed) {
    static const int order[15] = { 1, 9, 2, 10, 8, 3, 11, 4, 12, 5, 13, 6, 14, 7, 15 };
    int n[15];
    for (int i = 0; i < 15; ++i) n[i] = order[i];
    for (int i = 14; i > 0; --i) std::swap(n[i], n[roll(seed) % (uint32_t)(i + 1)]);
    // The black in the middle, one of each kind at the back corners.
    for (int i = 0; i < 15; ++i) if (n[i] == 8) std::swap(n[i], n[4]);
    if ((n[10] < 8) == (n[14] < 8)) for (int i = 11; i < 14; ++i) if ((n[i] < 8) != (n[10] < 8)) { std::swap(n[i], n[14]); break; }
    if ((n[10] < 8) == (n[14] < 8)) for (int i = 0; i < 10; ++i) if (i != 4 && (n[i] < 8) != (n[10] < 8)) { std::swap(n[i], n[14]); break; }
    for (PoolBall& b : ball) b = PoolBall();
    ball[0].pos = Vec3(-.5f * kHalfX, 0, 0);
    int k = 0;
    for (int row = 0; row < 5; ++row)
        for (int i = 0; i <= row; ++i, ++k)
            ball[n[k]].pos = Vec3(.5f * kHalfX + (float)row * R * 1.7322f, 0, ((float)i - .5f * (float)row) * 2.0008f * R) + Vec3((chance(seed) - .5f) * .0001f, 0, (chance(seed) - .5f) * .0001f);
    first = rails = 0; railAfter = scratch = false; potted.clear();
}
void PoolTable::strike(const PoolShot& s) {
    first = rails = 0; railAfter = scratch = false; potted.clear();
    PoolBall& b = ball[0];
    const Vec3 d = normalizeSafe(Vec3(s.dir.x, 0, s.dir.z), Vec3(1, 0, 0)), right = cross(Vec3(0, 1, 0), d);
    const float v = kFastest * sq(clampf(s.power, .03f, 1.0f)) * .92f + .25f, a = clampf(s.high, -1.0f, 1.0f) * .5f, c = clampf(s.side, -1.0f, 1.0f) * .5f;
    b.vel = d * v;
    // 5/2 v h / r^2: struck two fifths of the radius up it rolls from the start.
    b.spin = right * (2.5f * v * a / R) + Vec3(0, -2.5f * v * c / R, 0);
}
bool PoolTable::still() const {
    for (const PoolBall& b : ball) if (b.in && (lengthSq(b.vel) > 0 || std::fabs(b.spin.y) > .5f)) return false;
    return true;
}
bool PoolTable::free(const Vec3& p, int but) const {
    if (std::fabs(p.x) > kHalfX - R || std::fabs(p.z) > kHalfZ - R) return false;
    for (int i = 0; i < 16; ++i) if (i != but && ball[i].in && lengthXZ(ball[i].pos - p) < 2.02f * R) return false;
    return true;
}
double PoolTable::energy() const {
    double e = 0;
    for (const PoolBall& b : ball) if (b.in) e += .5 * lengthSq(b.vel) + .2 * R * R * lengthSq(b.spin);
    return e;
}
bool PoolTable::step(GameSounds* out) {
    const float h = kStep;
    bool moving = false;
    for (PoolBall& b : ball) {
        if (!b.in) continue;
        const float v2 = lengthSq(b.vel);
        if (v2 == 0 && lengthSq(b.spin) == 0) continue;
        moving = true;
        // How the lowest point slips over the cloth: v + w x (0, -R, 0).
        const Vec3 slip(b.vel.x + R * b.spin.z, 0, b.vel.z - R * b.spin.x);
        const float s = lengthXZ(slip);
        if (s > .0005f) {
            // Friction against the slip, until it rolls: 7/2 of its change of speed goes into the slip.
            const float dv = std::min(kSlide * kG * h, s * (2.0f / 7.0f));
            const Vec3 u = slip * (1 / s);
            b.vel -= u * dv;
            b.spin.x += u.z * dv * 2.5f / R;
            b.spin.z -= u.x * dv * 2.5f / R;
        } else {
            const float v = std::sqrt(v2), dv = kRoll * kG * h;
            if (v <= dv) b.vel = Vec3(); else b.vel = b.vel * (1 - dv / v);
            b.spin.x = b.vel.z / R;
            b.spin.z = -b.vel.x / R;
        }
        const float dy = kSpinStop * 5 * kG / (2 * R) * h;
        b.spin.y = std::fabs(b.spin.y) <= dy ? 0 : b.spin.y - signf(b.spin.y) * dy;
        b.pos += b.vel * h;
        b.pos.y = 0;
    }
    if (!moving) return false;
    // Ball on ball: equal weights, nearly all of it handed over, a little dragged round.
    for (int i = 0; i < 16; ++i) {
        if (!ball[i].in) continue;
        for (int k = i + 1; k < 16; ++k) {
            PoolBall &a = ball[i], &b = ball[k];
            if (!b.in) continue;
            const Vec3 d = b.pos - a.pos;
            const float l2 = d.x * d.x + d.z * d.z;
            if (l2 >= 4 * R * R) continue;
            const float l = std::max(std::sqrt(l2), 1e-6f);
            const Vec3 n = d * (1 / l);
            a.pos -= n * (R - .5f * l);
            b.pos += n * (R - .5f * l);
            const float in = dot(a.vel - b.vel, n);
            if (in <= 0) continue;
            if (i == 0 && !first) first = k;
            const float j = .5f * (1 + .955f) * in;
            Vec3 rub = a.vel - b.vel + cross(a.spin + b.spin, n * R);
            rub -= n * dot(rub, n);
            rub.y = 0;
            const float s = lengthXZ(rub);
            const Vec3 t = s > 1e-4f ? rub * (std::min(.055f * j, s / 7) / s) : Vec3();
            a.vel -= n * j + t;
            b.vel += n * j + t;
            const Vec3 turn = cross(n, t) * (2.5f / R);
            a.spin.y -= turn.y; b.spin.y -= turn.y;
            if (out && out->size() < 64 && in > .05f) out->push_back({ GameSound::Click, a.pos, saturate(in / 5) });
        }
    }
    for (int i = 0; i < 16; ++i) {
        PoolBall& b = ball[i];
        if (!b.in) continue;
        // Gone where the slate is: or out through a mouth, which is the same.
        bool down = std::fabs(b.pos.x) > kHalfX + .03f || std::fabs(b.pos.z) > kHalfZ + .03f;
        for (int k = 0; k < 6 && !down; ++k) down = lengthXZ(b.pos - pocket(k)) < mouth(k);
        if (down) {
            if (out && out->size() < 64) out->push_back({ GameSound::Pocket, b.pos, .6f });
            b.in = false; b.vel = b.spin = Vec3();
            if (i == 0) scratch = true; else potted.push_back(i);
            continue;
        }
        if (std::fabs(b.pos.x) < kHalfX - R && std::fabs(b.pos.z) < kHalfZ - R) continue;
        for (const Nose& e : kNose) {
            const Vec3 d = b.pos - on(e, b.pos);
            const float l = lengthXZ(d);
            if (l >= R || l < 1e-6f) continue;
            const Vec3 n = d * (1 / l), t = cross(Vec3(0, 1, 0), n);
            b.pos += n * (R - l);
            const float in = -dot(b.vel, n);
            if (in <= 0) continue;
            // Rubber gives back less the harder it is hit; the side spin takes hold of it.
            const float keep = clampf(.86f - .045f * in, .55f, .86f);
            const float slip = dot(b.vel, t) - R * b.spin.y;
            const float dv = clampf(-slip * (2.0f / 7.0f), -.17f * in * (1 + keep), .17f * in * (1 + keep));
            b.vel += n * (in * (1 + keep)) + t * dv;
            b.spin.y -= 2.5f * dv / R;
            b.spin.x *= .7f; b.spin.z *= .7f;
            ++rails;
            if (first) railAfter = true;
            if (out && out->size() < 64 && in > .1f) out->push_back({ GameSound::Cushion, b.pos, saturate(in / 4) });
        }
    }
    return true;
}

// ==================================== the game ===================================
void PoolGame::begin(int skill, bool playerBreaks, uint32_t seed) {
    stop();
    m_ready = false;
    strength = skill; mine = playerBreaks; m_seed = seed;
    open = breaking = true;
    group = winner = run = bestRun = 0;
    table.rack(seed);
    turn = Turn::Aim;
    shot = PoolShot();
    m_left = m_wait = 0;
    say(mine ? "Your break" : "The house breaks");
}
int PoolGame::leftOf(int g) const { int n = 0; for (int i = 1; i < 16; ++i) n += i != 8 && ofGroup(i, g) && table.ball[i].in; return n; }
bool PoolGame::legalFirst(int b, bool player) const {
    if (b < 1) return false;
    if (open) return b != 8 || breaking;
    const int g = groupOf(player);
    return leftOf(g) ? b != 8 && ofGroup(b, g) : b == 8;
}
bool PoolGame::place(const Vec3& p) {
    if (turn != Turn::Place || !table.free(p)) return false;
    table.ball[0] = PoolBall();
    table.ball[0].pos = Vec3(p.x, 0, p.z);
    turn = Turn::Aim;
    return true;
}
void PoolGame::strike(const PoolShot& s, GameSounds* out) {
    if (turn != Turn::Aim) return;
    shot = s;
    table.strike(s);
    turn = Turn::Rolling;
    m_left = 0;
    if (out) out->push_back({ GameSound::Click, table.ball[0].pos, s.power });
}
void PoolGame::settle() {
    // Read before the balls that went down change what was legal.
    int own = 0, other = 0;
    bool black = false;
    const int g = groupOf(mine);
    for (int b : table.potted) { if (b == 8) black = true; else if (g && ofGroup(b, g)) ++own; else ++other; }
    // legalFirst counts the balls still up: put back those of this shot for the question.
    PoolBall kept[16];
    for (int i = 0; i < 16; ++i) kept[i] = table.ball[i];
    for (int b : table.potted) table.ball[b].in = true;
    const bool legal = legalFirst(table.first, mine), cleared = g && leftOf(g) == 0;
    for (int i = 0; i < 16; ++i) table.ball[i] = kept[i];
    const bool foul = table.scratch || !legal || (!table.railAfter && table.potted.empty());
    const char* why = table.scratch ? "the cue ball went down" : !table.first ? "nothing was hit" : !legal ? "the wrong ball first" : "no cushion after the hit";
    turn = Turn::Aim;
    if (black && breaking && !table.scratch) {                    // the black off the break comes back up
        table.ball[8] = PoolBall();
        Vec3 p(.5f * PoolTable::kHalfX, 0, 0);
        while (!table.free(p, 8)) p.x -= R;
        table.ball[8].pos = p;
        black = false;
    }
    if (black) {
        turn = Turn::Over;
        winner = (cleared && !foul) == mine ? 1 : -1;
        say(cleared && !foul ? "The black is down" : foul ? "The black, and a foul" : "The black, too soon");
        return;
    }
    const bool was = mine;
    if (foul) {
        say(std::string("Foul: ") + why);
        run = 0;
        mine = !mine;
        turn = Turn::Place;
        table.ball[0].in = false;
    } else if (open && !breaking && !table.potted.empty()) {
        const int first_ = table.potted[0] < 8 ? 1 : 2;
        group = mine ? first_ : 3 - first_;
        open = false;
        for (int b : table.potted) run += mine && ofGroup(b, first_);
        say(std::string(mine ? "You have the " : "The house has the ") + (first_ == 1 ? "solids" : "stripes"));
    } else if (own || (breaking && other)) { if (mine) run += own + (breaking ? other : 0); }
    else { mine = !mine; run = 0; }
    bestRun = std::max(bestRun, run);
    breaking = false;
    if (was != mine) m_wait = 0;
    shot.side = shot.high = 0;
}
void PoolGame::update(float dt, GameSounds* out) {
    said = std::max(0.0f, said - dt);
    if (turn == Turn::Rolling) {
        m_left = std::min(m_left + dt, .1f);
        for (; m_left >= PoolTable::kStep; m_left -= PoolTable::kStep) if (!table.step(out)) { settle(); return; }
        return;
    }
    if (turn == Turn::Over || mine) return;
    m_wait += dt;
    if (!m_think.joinable()) {
        m_ready = false;
        m_put = Vec3(-.5f * PoolTable::kHalfX, 0, 0);
        const PoolTable t = table;
        const int g = groupOf(false), skill = strength;
        const bool o = open, hand = turn == Turn::Place;
        const uint32_t seed = m_seed += 991;
        m_think = std::thread([this, t, g, o, skill, seed, hand] { m_plan = choose(t, g, o, skill, seed, hand, &m_put, &m_halt); m_ready = true; });
        return;
    }
    if (!m_ready || m_wait < 1.4f) return;
    m_think.join();
    if (turn == Turn::Place && !place(m_put)) {
        Vec3 p(-.5f * PoolTable::kHalfX, 0, 0);
        for (int i = 0; i < 400 && !place(p); ++i) p = Vec3((chance(m_seed) - .5f) * 1.8f, 0, (chance(m_seed) - .5f) * .85f);
    }
    strike(m_plan, out);
}

PoolShot PoolGame::choose(const PoolTable& t, int g, bool open_, int skill, uint32_t seed, bool inHand, Vec3* put, const std::atomic<bool>* halt) {
    int left = 0;
    for (int i = 1; i < 16; ++i) left += t.ball[i].in && i != 8 && g && ofGroup(i, g);
    auto good = [&](int b) { return open_ ? b != 8 : left ? b != 8 && ofGroup(b, g) : b == 8; };
    auto clear_ = [&](const Vec3& a, const Vec3& b, int but1, int but2) {
        const Vec3 d = b - a;
        for (int i = 1; i < 16; ++i) {
            if (i == but1 || i == but2 || !t.ball[i].in) continue;
            const float k = clampf(dot(t.ball[i].pos - a, d) / std::max(dot(d, d), 1e-6f), 0.0f, 1.0f);
            if (lengthXZ(a + d * k - t.ball[i].pos) < 2.0f * R) return false;
        }
        return true;
    };
    struct Try { PoolShot s; Vec3 from; float ease; };
    std::vector<Try> all;
    std::vector<Vec3> starts;
    if (inHand) for (int i = 0; i < (skill ? 28 : 8); ++i) { const Vec3 p((chance(seed) - .5f) * 1.84f, 0, (chance(seed) - .5f) * .88f); if (t.free(p)) starts.push_back(p); }
    if (starts.empty()) starts.push_back(t.ball[0].in ? t.ball[0].pos : Vec3(-.5f * PoolTable::kHalfX, 0, 0));
    for (const Vec3& from : starts)
        for (int b = 1; b < 16; ++b) {
            if (!t.ball[b].in || !good(b)) continue;
            for (int k = 0; k < 6; ++k) {
                // Aim at the ball it would touch if one lay against the target on the far side from the pocket.
                Vec3 to = PoolTable::pocket(k);
                to.x *= .985f; to.z *= .97f;
                const Vec3 line = normalizeSafe(to - t.ball[b].pos, Vec3(1, 0, 0)), ghost = t.ball[b].pos - line * (2 * R), aim = ghost - from;
                const float cut = dot(normalizeSafe(aim, line), line), d1 = lengthXZ(aim), d2 = lengthXZ(to - t.ball[b].pos);
                if (cut < .22f || !clear_(from, ghost, b, 0) || !clear_(t.ball[b].pos, to, b, 0)) continue;
                Try y;
                y.from = from;
                y.s.dir = normalizeSafe(aim, line);
                y.ease = cut * cut / ((.35f + d1) * (.4f + d2));
                y.s.power = clampf(std::sqrt((.55f + .55f * (d1 + d2 / cut)) / PoolTable::kFastest), .22f, .85f);
                all.push_back(y);
            }
        }
    std::sort(all.begin(), all.end(), [](const Try& a, const Try& b) { return a.ease > b.ease; });
    const size_t most = skill == 0 ? 3 : skill == 1 ? 8 : 16;
    if (all.size() > most) all.resize(most);
    // Nothing to pot, or a poor chance: something legal at least, off a cushion if it must be.
    for (int i = 0; i < 36; ++i) {
        Try y;
        y.from = starts[0];
        const float a = TWO_PI * ((float)i + chance(seed)) / 36;
        y.s.dir = Vec3(std::sin(a), 0, std::cos(a));
        if (i < 15 && t.ball[i + 1].in && good(i + 1)) y.s.dir = normalizeSafe(t.ball[i + 1].pos - y.from, y.s.dir);
        y.s.power = .55f;
        y.ease = 0;
        if (all.size() < most + 24) all.push_back(y);
    }
    PoolShot best;
    float top = -1e9f;
    for (const Try& y : all) {
        // Tried out as it is, and by a good player also with draw, follow and a harder stroke.
        for (int v = 0; v < (y.ease > 0 && skill == 2 ? 4 : 1); ++v) {
            if (halt && *halt) return best;
            PoolTable w = t;
            w.ball[0] = PoolBall();
            w.ball[0].pos = y.from;
            PoolShot s = y.s;
            if (v == 1) s.high = -.7f;
            if (v == 2) s.high = .6f;
            if (v == 3) s.power = std::min(1.0f, s.power * 1.35f);
            w.strike(s);
            for (int k = 0; k < 14000 && w.step(); ++k) {}
            int own = 0, bad = 0;
            bool black = false;
            for (int b : w.potted) { if (b == 8) black = true; else if (good(b)) ++own; else ++bad; }
            const bool foul = w.scratch || !good(w.first) || (!w.railAfter && w.potted.empty());
            float worth = 10.0f * (float)own - 3.0f * (float)bad + 2 * y.ease - (foul ? 25.0f : 0.0f);
            if (black) worth += !foul && !left && !open_ ? 200.0f : -200.0f;
            if (skill == 2 && own && !foul) {
                // What it leaves: the nearest next ball, seen.
                float next = 9;
                for (int b = 1; b < 16; ++b) if (w.ball[b].in && good(b) && clear_(w.ball[0].pos, w.ball[b].pos, b, 0)) next = std::min(next, lengthXZ(w.ball[b].pos - w.ball[0].pos));
                worth += 2.0f / (.3f + next);
            }
            if (worth > top) { top = worth; best = s; if (put) *put = y.from; }
        }
    }
    // The hand that carries it out.
    static const float off[3] = { .030f, .010f, .0025f };
    const float a = (chance(seed) + chance(seed) - 1) * off[skill], c = std::cos(a), z = std::sin(a);
    best.dir = Vec3(best.dir.x * c + best.dir.z * z, 0, best.dir.z * c - best.dir.x * z);
    best.power = clampf(best.power * (1 + (chance(seed) - .5f) * (skill == 2 ? .04f : .16f)), .1f, 1.0f);
    return best;
}
} // namespace pm
