// CityGamesFish.cpp - see CityGamesFish.h. No such fish swims anywhere.
#include "CityGamesFish.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
const FishKind kKinds[kFish] = {
    { "Pier Perch",       5, 21, 0, 10.0f, .15f,  .9f, .7f, "Lives under the planks and eats what falls through them." },
    { "Slip Shiner",      6, 19, 1,  9.0f, .05f,  .3f, .5f, "A silver finger. Good for bait, better for soup." },
    { "Ferry Sole",       7, 18, 0,  6.0f, .3f,  1.6f, .8f, "Flat from all the hulls that pass over it, they say." },
    { "Copper Shad",      4, 10, 0,  6.0f, .5f,  2.2f, 1.1f, "Comes up the river with the first light." },
    { "Harbor Drum",     16, 23, 0,  5.0f, .8f,  4.5f, 1.0f, "Knocks on the piles in the evening. One hears it." },
    { "Bollard Bass",     5,  9, 0,  4.0f, 1.0f, 6.0f, 1.3f, "Keeps to its own post and fights for it." },
    { "Rope Eel",        21,  5, 0,  6.0f, .4f,  2.8f, 1.4f, "Ties itself in a knot on the way up." },
    { "Lamplighter",     19,  4, 1,  4.0f, .2f,  1.1f, .8f, "Gathers in the ring of light under a pier lamp." },
    { "Rainback",         0, 24, 2,  7.0f, .4f,  2.4f, 1.2f, "Rises only when drops break the water." },
    { "Gutter Trout",     6, 22, 2,  5.0f, .3f,  1.9f, 1.0f, "Washed out of the drains, and none the worse for it." },
    { "Foghorn Cod",      0, 24, 3,  6.0f, 1.5f, 9.0f, 1.0f, "Opens its mouth and lets out a low note." },
    { "Grey Pilot",       0, 24, 3,  3.0f, .9f,  3.8f, 1.5f, "Swims before ships in thick weather." },
    { "Midnight Skate",  23,  4, 0,  2.5f, 2.0f, 12.0f, 1.1f, "A dark sail along the bottom." },
    { "Kings Sturgeon",   3,  7, 0,  1.0f, 8.0f, 32.0f, 1.2f, "Older than the bridge. Put it back, really." },
    { "Tug Mackerel",    10, 17, 1,  5.0f, .3f,  1.5f, 1.6f, "Small, and pulls like something with a funnel." },
    { "Old Stevens",      0, 24, 0,  0.12f, 38.0f, 44.0f, 1.5f, "There is one. Everybody on the pier has lost him once." } };
constexpr float kLineLimit = 1.0f;
}
const FishKind& fishKind(int i) { return kKinds[std::min(std::max(i, 0), kFish - 1)]; }

float FishGame::appetite(int kind, float hour, float rain, float fog) {
    const FishKind& k = fishKind(kind);
    // In its hours, and tailing off over the hour before and after.
    float span = std::fmod(k.to - k.from + 24.0f, 24.0f), into = std::fmod(hour - k.from + 48.0f, 24.0f);
    if (k.to - k.from >= 24.0f) { span = 24; into = 12; }
    const float in = into <= span ? 1.0f : std::max(0.0f, 1 - std::min(into - span, 24 - into));
    const float sky = k.sky == 1 ? 1 - saturate(rain * 2) : k.sky == 2 ? saturate(rain * 3) : k.sky == 3 ? saturate((fog - .25f) * 3) : 1.0f;
    return k.often * in * sky;
}
int FishGame::taker(float hour, float rain, float fog, float roll) {
    float all = 0;
    for (int i = 0; i < kFish; ++i) all += appetite(i, hour, rain, fog);
    float at = saturate(roll) * all;
    int last = -1;
    for (int i = 0; i < kFish; ++i) {
        const float a = appetite(i, hour, rain, fog);
        if (a <= 0) continue;
        last = i;
        if ((at -= a) <= 0) break;
    }
    return last;
}
float FishGame::rnd() { m_seed = m_seed * 1664525u + 1013904223u; return (float)((m_seed >> 8) & 0xFFFF) / 65535.0f; }
void FishGame::begin(uint32_t seed) { *this = FishGame(); m_seed = seed; }
Vec3 FishGame::reach(const Vec3& feet, const Vec3& aim, float power) {
    const Vec3 flat = normalizeSafe(Vec3(aim.x, 0, aim.z), Vec3(0, 0, 1)), p = feet + flat * lerpf(4.5f, 26.0f, saturate(power));
    return Vec3(p.x, 0, p.z);
}
void FishGame::lose(const char* why, GameSounds* out) {
    state = State::Lost;
    word = why; said = 2.6f; m_time = 0;
    if (out) out->push_back({ GameSound::Snap, floatAt, .7f });
}
void FishGame::update(const FishFeed& f, GameSounds* out) {
    if (!(f.dt > 0)) return;
    const float dt = std::min(f.dt, .1f);
    const bool press = f.hold && !m_was, let = !f.hold && m_was;
    m_was = f.hold;
    said = std::max(0.0f, said - dt);
    m_time += dt;
    const Vec3 flat = normalizeSafe(Vec3(f.aim.x, 0, f.aim.z), Vec3(0, 0, 1)), right = cross(Vec3(0, 1, 0), flat);
    grip = f.feet + Vec3(0, 1.05f, 0) + flat * .35f + right * .2f;
    float lift = state == State::Charging ? 1.05f + .5f * power : state == State::Fight ? .95f : state == State::Flying ? .35f : .55f;
    switch (state) {
    case State::Ready:
        line = tension = slack = power = 0;
        if (press) { state = State::Charging; power = 0; }
        break;
    case State::Charging:
        power = std::min(1.0f, power + dt * .9f);
        if (!let) break;
        if (!f.open) { state = State::Ready; word = "No water there"; said = 1.6f; break; }
        state = State::Flying;
        m_from = tip;
        m_to = reach(f.feet, f.aim, power);
        m_time = 0;
        break;
    case State::Flying: {
        const float k = saturate(m_time / 1.1f);
        floatAt = lerp(m_from, Vec3(m_to.x, f.water, m_to.z), k) + Vec3(0, 3.6f * k * (1 - k) * (1 + power), 0);
        if (k < 1) break;
        state = State::Waiting;
        // Nothing much about: longer. The water always has something in it, though.
        float about = 0;
        for (int i = 0; i < kFish; ++i) about += appetite(i, f.hour, f.rain, f.fog);
        m_wait = (4 + 16 * rnd()) * clampf(24.0f / std::max(about, 1.0f), .6f, 2.2f);
        m_nibble = m_wait * (.4f + .4f * rnd());
        m_time = 0;
        if (out) out->push_back({ GameSound::Splash, floatAt, .3f });
        break;
    }
    case State::Waiting: {
        line = lengthXZ(floatAt - f.feet);
        const float shy = std::exp(-sq((m_time - m_nibble) / .25f));
        floatAt.y = f.water + .012f * std::sin(2.1f * m_time) - .05f * shy;
        if (press) { state = State::Ready; word = m_time > m_nibble - .3f && m_time < m_wait ? "Too early" : ""; said = 1.4f; break; }
        if (m_time < m_wait) break;
        state = State::Bite;
        m_time = 0;
        fish = taker(f.hour, f.rain, f.fog, rnd());
        const FishKind& k = fishKind(fish);
        // Most are nearer the small end.
        const float big = rnd();
        kilos = lerpf(k.light, k.heavy, big * big);
        if (out) out->push_back({ GameSound::Splash, floatAt, .5f });
        break;
    }
    case State::Bite:
        floatAt.y = f.water - .28f * saturate(m_time * 6);
        if (press) {
            state = State::Fight;
            m_time = m_turn = m_over = 0;
            tension = .35f; slack = 0; running = true;
            m_strength = fishKind(fish).fight * (.55f + .22f * std::sqrt(kilos));
            m_side = right * (rnd() < .5f ? -1.0f : 1.0f);
        } else if (m_time > .95f) { fish = -1; lose("It has let go", nullptr); }
        break;
    case State::Fight: {
        // It runs and rests by turns, tiring as it goes.
        if ((m_turn -= dt) < 0) { running = !running; m_turn = running ? .8f + 1.6f * rnd() : 1.2f + 1.8f * rnd(); if (rnd() < .5f) m_side = -m_side; }
        const float tired = std::exp(-m_time / (9 + 5 * m_strength)), pull = m_strength * tired * (running ? 1.0f : .30f);
        const float want = f.hold ? .32f + .80f * pull : .22f * pull;
        tension += (want - tension) * (1 - std::exp(-3.0f * dt));
        // Reeled in while it rests, given out while it runs.
        const float in = f.hold ? 2.6f * std::max(.25f, 1.2f - .6f * pull) : 0.0f, off = (running ? 2.1f : .2f) * pull * (f.hold ? .35f : 1.0f);
        line = clampf(line - (in - off) * dt, 0.0f, 48.0f);
        const Vec3 away = normalizeSafe(Vec3(floatAt.x - f.feet.x, 0, floatAt.z - f.feet.z), flat);
        Vec3 at = f.feet + normalizeSafe(away + m_side * (running ? .35f * dt : .08f * dt), away) * line;
        floatAt = Vec3(at.x, f.water - .04f - .05f * std::fabs(std::sin(7 * m_time)), at.z);
        m_over = tension > kLineLimit ? m_over + dt : std::max(0.0f, m_over - 2 * dt);
        // A slack line lets the hook work loose, but only while the fish is not pulling it tight itself.
        slack = clampf(slack + (tension < .10f ? dt / 2.2f : -dt / 1.2f), 0.0f, 1.0f);
        if (f.hold && out && std::fmod(m_time, .18f) < dt) out->push_back({ GameSound::Reel, tip, tension });
        if (m_over > .7f) { lose("The line has parted", out); break; }
        if (slack >= 1) { lose("Off the hook", out); break; }
        if (line >= 48.0f) { lose("All the line is gone", out); break; }
        if (line < 3.2f) {
            state = State::Landed;
            caught = fish; m_time = 0; tension = 0;
            word = ""; said = 0;
            if (out) out->push_back({ GameSound::Win, floatAt, .5f });
        }
        break;
    }
    case State::Landed: if (press && m_time > .8f) state = State::Ready; break;
    case State::Lost: if (m_time > 1.2f) { state = State::Ready; } break;
    }
    // Two metres and a half of rod, its end drawn toward what pulls on it.
    bend += ((state == State::Fight ? tension : state == State::Bite ? .3f : 0.0f) - bend) * (1 - std::exp(-9 * dt));
    lift -= .45f * bend;
    tip = grip + (flat * std::cos(lift) + Vec3(0, std::sin(lift), 0)) * 2.4f;
    if (state == State::Ready || state == State::Charging || state == State::Landed || state == State::Lost) floatAt = tip - Vec3(0, state == State::Landed ? .9f : .6f, 0);
}
} // namespace pm
