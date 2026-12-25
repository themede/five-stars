// CityVoicesWorks.cpp - building sites, the machinery behind the walls, kitchens and
// doors, dogs, the ball court, and the air of a closed room.
#include "CityVoicesKit.h"

namespace pm {
namespace cityvoice {
namespace {

// ---- hammering ------------------------------------------------------------------
// A nail goes in over half a dozen blows, and each rings higher than the last because
// less of it is left. Two carpenters. Variant 1 is scaffold being knocked together.
struct Hammer final : Synth {
    struct Hand { Clock next; int left = 0; float nail = 0.0f, power = 0.0f; Mode ping, clang, board; Blow blow; Swell grit; } hand[2];
    Rng    rng;
    bool   steel;
    Filter chip;

    Hammer(int variant, uint32_t seed) : rng(seed), steel(variant == 1) { hand[0].next.left = 0.1f; hand[1].next.left = rng.in(1.0f, 2.5f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        chip.set(2600.0f, 0.8f, dt);
        for (Hand& h : hand) {
            h.ping.set(steel ? 1730.0f + 60.0f * h.nail : 1500.0f + 1300.0f * h.nail, steel ? 0.7f : 0.09f, dt);
            h.clang.set(steel ? 655.0f : 860.0f, steel ? 1.1f : 0.05f, dt);
            h.board.set(steel ? 240.0f : 205.0f, 0.09f, dt);
        }
        const float soft = share(steel ? 2400.0f : 1700.0f, dt), up = share(1800.0f, dt), down = share(45.0f, dt);
        for (int i = 0; i < n; ++i) {
            const float w = rng.white();
            float s = 0.0f;
            for (Hand& h : hand) {
                if (h.next.run(dt)) {
                    if (h.left <= 0) { h.left = 4 + rng.below(5); h.nail = 0.0f; h.power = rng.in(0.6f, 1.0f); }
                    const float p = h.power * rng.in(0.8f, 1.0f);
                    h.blow.hit(p); h.grit.hit(p);
                    h.nail = std::min(h.nail + 0.16f, 1.0f);
                    --h.left;
                    h.next.left = h.left > 0 ? rng.in(0.33f, 0.40f) : rng.in(1.0f, 4.5f) * (1.5f - d.effort);
                }
                const float b = h.blow.run(soft);
                s += 0.30f * h.ping.run(b) + 0.34f * h.clang.run(b) + 0.45f * h.board.run(b) + 0.22f * h.grit.run(up, down) * chip.band(w);
            }
            out[i] = 0.75f * s;
        }
    }
};

// ---- drilling -------------------------------------------------------------------
// Variant 0: a hammer drill into a wall; the motor drops when the bit bites. 1: a
// breaker on the road, nineteen blows a second off a hose.
struct Drill final : Synth {
    Rng    rng;
    bool   breaker;
    Clock  turn;
    bool   on = false;
    float  spin = 0.0f;
    Phase  blow, motor, gear;
    Blow   hit;
    Mode   body[3];
    Swell  puff;
    Pink   pink;
    Filter dust, jet;
    Glide  bite;
    Drift  lean;

    Drill(int variant, uint32_t seed) : rng(seed), breaker(variant == 1) { turn.left = 0.15f; }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        if (turn.run(block)) {
            on = !on;
            turn.left = on ? rng.in(1.6f, 6.0f) : rng.in(0.7f, 5.0f) * (1.5f - d.effort);
        }
        spin += ((on ? 1.0f : 0.0f) - spin) * (1.0f - std::exp(-block * (on ? 7.0f : 3.2f)));
        const float l = lean.run(rng, block * 1.7f), work = on ? spin : 0.0f;
        bite.aim(work * work * (0.85f + 0.15f * l), n);
        static constexpr float kDrill[3] = { 390.0f, 1240.0f, 2750.0f }, kBreak[3] = { 74.0f, 530.0f, 1660.0f };
        for (int k = 0; k < 3; ++k) body[k].set((breaker ? kBreak : kDrill)[k], breaker ? 0.07f / (1.0f + (float)k) + 0.03f : 0.022f, dt);
        dust.set(breaker ? 900.0f : 1900.0f, 0.7f, dt);
        jet.set(2400.0f, 0.7f, dt);
        const float beats = (breaker ? 19.0f : 47.0f) * spin * (1.0f + 0.03f * l) * dt, hz = (560.0f - 90.0f * bite.v) * spin * dt;
        const float soft = share(breaker ? 800.0f : 2200.0f, dt), up = share(500.0f, dt), down = share(22.0f, dt);
        for (int i = 0; i < n; ++i) {
            const float g = bite.run(), w = rng.white(), p = pink.run(w);
            if (blow.step(beats)) { hit.hit(g * rng.in(0.75f, 1.0f)); puff.hit(g); }
            motor.step(hz); gear.step(hz * 0.37f);
            const float b = hit.run(soft);
            if (breaker)
                out[i] = 0.40f * body[0].run(b) + 0.62f * body[1].run(b) + 0.55f * body[2].run(b) + puff.run(up, down) * (0.30f * jet.band(w) + 0.5f * dust.band(p));
            else
                out[i] = 0.36f * (body[0].run(b) + body[1].run(b) + 0.8f * body[2].run(b)) + 0.55f * g * dust.band(p)
                       + 0.11f * spin * (hz > 1.0e-6f ? sawOf(motor.p, hz) : 0.0f) + 0.08f * spin * gear.sine();
        }
    }
};

// ---- the compressor on its trailer ----------------------------------------------
struct Compressor final : Synth {
    Rng    rng;
    Phase  fire, fan;
    Blow   shot;
    Mode   box[2];
    Pink   pink;
    Filter air, spit;
    Swell  valve;
    Clock  load;
    bool   working = true;
    float  rate = 22.0f;
    Pole   dc;

    Compressor(int, uint32_t seed) : rng(seed) { load.left = rng.in(3.0f, 9.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        if (load.run(block)) {
            working = !working;
            load.left = working ? rng.in(6.0f, 14.0f) : rng.in(3.0f, 8.0f);
            if (!working) valve.hit(0.7f);                  // the tank is full: it spits
        }
        rate += ((working ? 30.0f : 21.0f) - rate) * (1.0f - std::exp(-block * 1.6f));
        box[0].set(88.0f, 0.06f, dt); box[1].set(247.0f, 0.035f, dt);
        air.set(700.0f, 0.7f, dt); spit.set(3300.0f, 0.7f, dt);
        const float soft = share(420.0f, dt), up = share(40.0f, dt), down = share(0.9f, dt), low = share(28.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (fire.step(rate * dt)) shot.hit(rng.in(0.8f, 1.0f));
            fan.step(rate * 3.5f * dt);
            const float b = shot.run(soft), w = rng.white(), p = pink.run(w);
            const float x = 0.55f * shot.v + 0.40f * box[0].run(b) + 0.28f * box[1].run(b);
            out[i] = 0.52f * (x - dc.low(x, low)) + 0.42f * (0.7f + 0.3f * fan.sine()) * air.band(p) + 0.34f * valve.run(up, down) * spit.band(w);
        }
    }
};

// ---- a fan behind a grille ------------------------------------------------------
struct Vent final : Synth {
    Rng    rng;
    Phase  blade[2], hum;
    Pink   pink;
    Filter duct, grille;
    Drift  hunt;
    float  hz, buzz;

    Vent(int, uint32_t seed) : rng(seed) { hz = rng.in(82.0f, 168.0f); buzz = rng.in(0.02f, 0.10f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, a = hz * (1.0f + 0.004f * hunt.run(rng, (float)n * dt * 0.8f)) * dt;
        duct.set(2.4f * hz, 0.9f, dt);
        grille.set(1700.0f, 0.6f, dt);
        const float g = 0.5f + 0.5f * d.effort;
        for (int i = 0; i < n; ++i) {
            blade[0].step(a); blade[1].step(a * 2.013f); hum.step(120.0f * dt);
            const float p = pink.run(rng.white()), beat = blade[0].sine();
            out[i] = g * (0.12f * beat + 0.06f * blade[1].sine() + buzz * 0.5f * hum.sine() + (0.72f + 0.10f * beat) * duct.band(p) + 0.34f * grille.band(p));
        }
    }
};

// ---- steam out of the street ----------------------------------------------------
struct Steam final : Synth {
    Rng    rng;
    Pink   pink;
    Filter jet, throat;
    Drift  force, colour;
    Glide  g;
    Clock  spit;
    Swell  drop;

    Steam(int, uint32_t seed) : rng(seed) { spit.left = rng.in(0.2f, 2.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt, f = force.run(rng, block * 0.6f);
        jet.set(3600.0f + 900.0f * colour.run(rng, block * 0.9f), 0.7f, dt);
        throat.set(610.0f + 120.0f * f, 1.4f, dt);
        g.aim((0.45f + 0.55f * d.effort) * (0.75f + 0.25f * f), n);
        const float up = share(300.0f, dt), down = share(20.0f, dt);
        for (int i = 0; i < n; ++i) {
            // Water in the pipe: it gargles.
            if (spit.run(dt)) { drop.hit(rng.in(0.2f, 0.9f)); spit.left = rng.chance(0.7f) ? rng.in(0.04f, 0.16f) : rng.in(0.6f, 3.0f); }
            const float w = rng.white(), k = drop.run(up, down);
            out[i] = g.run() * (0.27f * jet.band(w) - (0.45f + 1.1f * k) * throat.band(pink.run(w)));
        }
    }
};

// ---- a kitchen and its dining room ----------------------------------------------
// Plates on plates, forks on plates, a pan on the stove. Things come in handfuls.
struct Clatter final : Synth {
    static constexpr int kThings = 5;
    struct Thing { Mode a, b; Blow blow; float hz = 2000, ring = 0.1f; } thing[kThings];
    Rng    rng;
    Clock  next, sizzle;
    int    burst = 0;
    Pink   pink;
    Filter pan;
    Glide  fry;
    float  heat = 0.0f;

    Clatter(int, uint32_t seed) : rng(seed) { next.left = 0.1f; sizzle.left = rng.in(1.0f, 4.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        if (sizzle.run(block)) { heat = heat > 0.0f ? 0.0f : rng.in(0.3f, 1.0f); sizzle.left = rng.in(3.0f, 9.0f); }
        fry.aim(fry.v + (heat - fry.v) * (1.0f - std::exp(-block * 1.5f)), n);
        pan.set(5200.0f, 0.6f, dt);
        for (Thing& t : thing) { t.a.set(t.hz, t.ring, dt); t.b.set(t.hz * 1.63f, 0.6f * t.ring, dt); }
        const float soft = share(3200.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (next.run(dt)) {
                Thing& t = thing[rng.below(kThings)];
                const float sort = rng.unit();
                // Cutlery, china, glass, and now and then a pot.
                t.hz   = sort < 0.4f ? rng.in(3300.0f, 6200.0f) : sort < 0.75f ? rng.in(1300.0f, 2600.0f) : sort < 0.93f ? rng.in(2300.0f, 3800.0f) : rng.in(420.0f, 800.0f);
                t.ring = sort < 0.4f ? 0.10f : sort < 0.75f ? 0.06f : sort < 0.93f ? 0.30f : 0.22f;
                t.a.set(t.hz, t.ring, dt); t.b.set(t.hz * 1.63f, 0.6f * t.ring, dt);
                t.blow.hit(rng.in(0.15f, 0.75f));
                if (burst <= 0) burst = 1 + rng.below(6);
                next.left = --burst > 0 ? rng.in(0.03f, 0.17f) : rng.in(0.25f, 1.9f) * (1.6f - d.effort);
            }
            const float w = rng.white();
            float s = 0.0f;
            for (Thing& t : thing) { const float b = t.blow.run(soft); s += t.a.run(b) + 0.5f * t.b.run(b); }
            out[i] = 0.42f * s + 0.07f * fry.run() * pan.band(w) * (0.7f + 3.0f * std::fabs(pink.run(w)));
        }
    }
};

// ---- a shop door ----------------------------------------------------------------
// The latch, a bell on a spring that goes on talking, and the closer bringing it to.
struct ShopDoor final : Synth {
    Rng   rng;
    float t = 0.0f;
    int   jingle = 0;
    float next = 0.09f;
    Mode  bell[3], latch, frame;
    Blow  tap, thud;
    bool  opened = false, shut = false;

    ShopDoor(int, uint32_t seed) : rng(seed) { hz = rng.in(2050.0f, 2900.0f); }
    float hz;

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        bell[0].set(hz, 0.55f, dt); bell[1].set(hz * 1.51f, 0.40f, dt); bell[2].set(hz * 2.17f, 0.22f, dt);
        latch.set(1150.0f, 0.03f, dt); frame.set(132.0f, 0.11f, dt);
        const float hard = share(2600.0f, dt), soft = share(600.0f, dt);
        for (int i = 0; i < n; ++i) {
            t += dt;
            if (!opened) { opened = true; thud.hit(0.35f); }
            if (!shut && t > 1.75f) { shut = true; thud.hit(0.9f); tap.hit(0.18f); }
            if (jingle < 9 && t > next) { tap.hit(0.6f * std::exp(-0.28f * (float)jingle) * rng.in(0.6f, 1.0f)); ++jingle; next = t + rng.in(0.06f, 0.13f); }
            const float a = tap.run(hard), b = thud.run(soft);
            out[i] = 0.26f * (bell[0].run(a) + 0.6f * bell[1].run(a) + 0.3f * bell[2].run(a)) + 0.30f * latch.run(b) + 0.50f * frame.run(b);
        }
    }
};

// ---- dogs, and the park's sea lions ---------------------------------------------
struct DogSort { float hz, len, size, gap; int most; float rough; };
constexpr DogSort kDog[(int)CityDog::Count] = {
    { 620.0f, 0.10f, 1.55f, 0.17f, 6, 0.20f }, { 390.0f, 0.15f, 1.15f, 0.26f, 4, 0.30f },
    { 235.0f, 0.19f, 0.85f, 0.38f, 3, 0.45f }, { 300.0f, 0.34f, 1.00f, 0.30f, 6, 0.55f } };
const DogSort& dogOf(int v) { return kDog[(v < 0 ? 0 : v) % (int)CityDog::Count]; }
int barksOf(const DogSort& s, uint32_t seed) { return 1 + (int)((seed >> 5) % (uint32_t)s.most); }

struct Dog final : Synth {
    const DogSort& s;
    Rng    rng;
    Throat throat;
    Pink   pink;
    Phase  rasp;
    int    left;
    float  t = -0.02f, hz, power = 1.0f;
    Pole   dc;

    Dog(int variant, uint32_t seed) : s(dogOf(variant)), rng(seed), left(barksOf(s, seed)) { hz = s.hz * rng.in(0.92f, 1.08f); throat.size = s.size; }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, u0 = saturate(t / s.len);
        throat.vowel(u0 < 0.5f ? 5 : 3, 0.5f);               // the jaw snaps open and falls shut
        throat.shape(dt);
        const float low = share(90.0f, dt);
        for (int i = 0; i < n; ++i) {
            t += dt;
            if (t > s.len + s.gap && left > 1) { --left; t = 0.0f; power = rng.in(0.7f, 1.0f); hz = s.hz * rng.in(0.90f, 1.10f); }
            const float u = t / s.len;
            float x = 0.0f;
            if (u > 0.0f && u < 1.0f) {
                const float e = saturate(u * 9.0f) * saturate((1.0f - u) * 2.2f) * power;
                rasp.step(58.0f * dt);
                const float cry = hz * (0.75f + 0.95f * u * (1.0f - u) * 4.0f * 0.5f);
                x = e * (1.0f - s.rough * (0.5f + 0.5f * rasp.sine()));
                x *= throat.run(cry, dt, 0.7f * pink.run(rng.white()));
            }
            out[i] = 0.62f * (x - dc.low(x, low));
        }
    }
};

// ---- a game of basketball -------------------------------------------------------
// The ball rings: it is a skin full of air. Then a shot: the board, the iron, the chain
// net or none of them. Shoes answer the turns.
struct Ball final : Synth {
    Rng    rng;
    Mode   skin[3], rim[2], board;
    Blow   floor, iron, plank;
    Swell  net, shoe;
    Phase  squeak;
    Pink   pink;
    Filter chain;
    Clock  next, step;
    int    bounces = 6;
    float  high = 0.0f, beat = 0.55f, squeakHz = 1900.0f, shot = 0.0f;
    int    fate = -1;

    Ball(int, uint32_t seed) : rng(seed) { next.left = 0.1f; step.left = rng.in(0.5f, 2.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        skin[0].set(92.0f, 0.10f, dt); skin[1].set(228.0f, 0.13f, dt); skin[2].set(655.0f, 0.10f, dt);
        rim[0].set(487.0f, 0.5f, dt); rim[1].set(1312.0f, 0.35f, dt); board.set(168.0f, 0.14f, dt);
        chain.set(5200.0f, 1.2f, dt);
        const float soft = share(750.0f, dt), hard = share(2000.0f, dt), up = share(120.0f, dt), down = share(6.0f, dt), quick = share(14.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (next.run(dt)) {
                if (bounces > 0) {
                    --bounces;
                    floor.hit((0.7f + 0.3f * d.effort) * rng.in(0.7f, 1.0f));
                    next.left = beat * rng.in(0.92f, 1.08f);
                    if (bounces == 0) { next.left = rng.in(0.8f, 1.2f); fate = rng.below(4); }
                } else if (fate >= 0) {
                    if (fate <= 1) plank.hit(0.8f);
                    if (fate != 3) iron.hit(fate == 2 ? 0.8f : 0.4f);
                    if (fate != 2) net.hit(0.8f);
                    fate = -1; high = 0.8f; next.left = 0.75f;
                } else if (high > 0.12f) {                    // nobody caught it: lower and quicker
                    floor.hit(high); high *= 0.68f; next.left = 0.2f + 0.7f * high;
                } else { high = 0.0f; bounces = 3 + rng.below(12); beat = rng.in(0.36f, 0.72f); next.left = rng.in(0.5f, 3.0f) * (1.6f - d.effort); }
            }
            if (step.run(dt)) { shoe.hit(rng.in(0.2f, 0.8f)); squeakHz = rng.in(1500.0f, 2700.0f); step.left = rng.in(0.5f, 4.0f); }
            const float f = floor.run(soft), r = iron.run(hard), b = plank.run(soft), w = rng.white();
            const float q = shoe.run(up, quick);
            squeak.step(squeakHz * (0.9f + 0.25f * q) * dt);
            out[i] = 0.46f * skin[0].run(f) + 0.55f * skin[1].run(f) + 0.20f * skin[2].run(f) + 0.24f * rim[0].run(r) + 0.18f * rim[1].run(r)
                   + 0.5f * board.run(b) + 0.16f * net.run(up, down) * chain.band(w) + 0.06f * q * squeak.sine() * (1.0f + pink.run(w));
        }
    }
};

// ---- the air of a room ----------------------------------------------------------
// Nobody hears it until it is missing. A shop has a fridge, a hall has a breath as
// wide as itself, a tunnel has a draught and water dripping into it.
struct RoomAir final : Synth {
    Rng    rng;
    int    sort;
    Pink   pink;
    Filter low, mid;
    Phase  hum[2];
    Drift  breath;
    Glide  g;
    Clock  drip;
    Mode   drop;
    Blow   blow;

    RoomAir(int variant, uint32_t seed) : rng(seed), sort((variant < 0 ? 0 : variant) % (int)CityRoomAir::Count) { drip.left = rng.in(0.8f, 3.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, b = breath.run(rng, (float)n * dt * 0.25f);
        static constexpr float kLow[3] = { 190.0f, 130.0f, 78.0f }, kMid[3] = { 900.0f, 460.0f, 300.0f };
        low.set(kLow[sort] * (1.0f + 0.15f * b), 0.7f, dt);
        mid.set(kMid[sort] * (1.0f + 0.3f * b), sort == 2 ? 2.0f : 0.6f, dt);
        g.aim(1.0f + 0.35f * b, n);
        drop.set(1480.0f + 400.0f * b, 0.05f, dt);
        const float hz = 60.0f * dt, soft = share(1500.0f, dt), buzz = sort == 0 ? 0.13f : sort == 1 ? 0.03f : 0.0f;
        for (int i = 0; i < n; ++i) {
            hum[0].step(hz); hum[1].step(2.0f * hz);
            if (sort == 2 && drip.run(dt)) { blow.hit(rng.in(0.1f, 0.4f)); drip.left = rng.in(0.7f, 5.0f); }
            const float p = pink.run(rng.white());
            out[i] = g.run() * (0.95f * low.low(p) - 0.32f * mid.band(p)) + buzz * (0.6f * hum[0].sine() + hum[1].sine()) + 0.35f * drop.run(blow.run(soft));
        }
    }
};

} // namespace

float dogLife(int variant, uint32_t seed) {
    const DogSort& s = dogOf(variant);
    return 0.15f + (float)barksOf(s, seed) * (s.len + s.gap);
}

Synth* makeWorks(void* room, CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::Hammer:     return put<Hammer>(room, variant, seed);
    case CityVoiceKind::Drill:      return put<Drill>(room, variant, seed);
    case CityVoiceKind::Compressor: return put<Compressor>(room, variant, seed);
    case CityVoiceKind::Vent:       return put<Vent>(room, variant, seed);
    case CityVoiceKind::Steam:      return put<Steam>(room, variant, seed);
    case CityVoiceKind::Clatter:    return put<Clatter>(room, variant, seed);
    case CityVoiceKind::ShopDoor:   return put<ShopDoor>(room, variant, seed);
    case CityVoiceKind::Dog:        return put<Dog>(room, variant, seed);
    case CityVoiceKind::Basketball: return put<Ball>(room, variant, seed);
    case CityVoiceKind::RoomTone:   return put<RoomAir>(room, variant, seed);
    default:                        return nullptr;
    }
}

} // namespace cityvoice
} // namespace pm
