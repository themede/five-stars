// CityVoicesPeople.cpp - people talking, none of it words. What makes a murmur sound
// like people is not what is said: it is a buzz near a voice's pitch, a mouth moving
// through vowels four or five times a second, breath where the consonants go, a tune
// that falls at the end of a sentence, and then somebody else's turn.
#include "CityVoicesKit.h"

namespace pm {
namespace cityvoice {
namespace {

struct Talker {
    Throat throat;
    Filter lip;
    float  base = 120.0f, hz = 120.0f, rate = 4.5f, power = 1.0f;
    float  left = 0.0f, pause = 0.0f, t = 0.0f, len = 0.2f, stress = 0.5f, open = 0.0f, hush = 0.0f;
    float  sentence = 1.0f, said = 0.0f;
    int    vowel = 0;

    void be(Rng& r, float size, float pitch) {
        throat.size = size; base = hz = pitch;
        rate = r.in(3.8f, 5.6f); power = r.in(0.55f, 1.0f);
        pause = r.in(0.0f, 1.6f);
    }
    void syllable(Rng& r) {
        t = 0.0f; len = r.in(0.75f, 1.4f) / rate; stress = r.chance(0.35f) ? 1.0f : r.in(0.45f, 0.75f);
        vowel = r.below(7);
        hush = r.chance(0.4f) ? r.in(0.15f, 0.55f) : 0.0f;      // it begins with an s or a t
    }
    // Once a block. `keen` is how little anybody waits for a turn.
    void think(Rng& r, float block, float dt, float keen) {
        if (pause > 0.0f) {
            if ((pause -= block) <= 0.0f) { sentence = r.in(0.8f, 3.4f); said = 0.0f; syllable(r); }
        } else {
            said += block;
            if (t >= len) {
                if (said > sentence) pause = r.in(0.35f, 3.6f) * (1.4f - keen);
                else syllable(r);
            }
        }
        const float through = saturate(said / sentence);
        const float tune = base * (1.14f - 0.26f * through + 0.16f * (stress - 0.6f));
        hz += (tune - hz) * 0.10f;
        throat.vowel(vowel, 0.07f);
        throat.shape(dt);
        lip.set(4300.0f, 0.9f, dt);
    }
    float run(Rng& r, float dt) {
        float want = 0.0f, hiss = 0.0f;
        if (pause <= 0.0f && t < len) {
            t += dt;
            const float u = t / len;
            want = u < 0.18f ? 0.12f : u < 0.85f ? stress : 0.15f;
            if (u < 0.22f) hiss = hush;
        }
        open += (want - open) * 0.0045f;
        const float w = r.white(), voice = throat.run(hz, dt, 0.02f * w);
        return power * (open * voice + 0.10f * lip.band(w * hiss * (0.3f + open)));
    }
};

// ---- a pavement full ------------------------------------------------------------
// Four who can almost be made out, over the mass of the rest: noise in the shape of a
// voice, swelling as talk does. `effort` is how many there are.
struct Murmur final : Synth {
    Rng    rng;
    Talker who[4];
    Pink   pink;
    Filter mass[2];
    Drift  heave[2];
    Glide  g[2], near4;

    Murmur(int, uint32_t seed) : rng(seed) {
        for (Talker& t : who) {
            const bool woman = rng.chance(0.5f);
            t.be(rng, (woman ? 1.17f : 1.0f) * rng.in(0.95f, 1.06f), woman ? rng.in(175.0f, 235.0f) : rng.in(92.0f, 140.0f));
        }
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        for (Talker& t : who) t.think(rng, block, dt, 0.4f + 0.6f * d.effort);
        mass[0].set(520.0f + 90.0f * heave[0].from, 1.0f, dt);
        mass[1].set(1350.0f + 250.0f * heave[1].from, 1.2f, dt);
        g[0].aim(d.effort * (0.75f + 0.35f * heave[0].run(rng, block * 3.6f)), n);
        g[1].aim(d.effort * (0.40f + 0.28f * heave[1].run(rng, block * 4.7f)), n);
        near4.aim(0.45f + 0.55f * d.effort, n);
        for (int i = 0; i < n; ++i) {
            const float p = pink.run(rng.white());
            float s = 0.0f;
            for (Talker& t : who) s += t.run(rng, dt);
            out[i] = 0.42f * near4.run() * s + 0.42f * (g[0].run() * mass[0].band(p) + g[1].run() * mass[1].band(p));
        }
    }
};

// ---- a call across a market -----------------------------------------------------
// Three or four long syllables on a tune of the seller's own, the same every time:
// that is how the regulars know who it is.
struct Call final : Synth {
    static constexpr int kMost = 5;
    Rng    rng;
    Throat throat;
    Filter lip;
    float  base, note[kMost], len[kMost], hz;
    int    vowel[kMost], count, at = 0;
    float  t = 0.0f, wait, open = 0.0f;
    Phase  shake;

    Call(int, uint32_t seed) : rng(seed) {
        const bool woman = rng.chance(0.4f);
        throat.size = woman ? 1.17f : 1.0f;
        base = woman ? rng.in(290.0f, 360.0f) : rng.in(180.0f, 235.0f);
        count = 3 + rng.below(3);
        static constexpr float kStep[5] = { 1.0f, 1.125f, 1.25f, 1.5f, 0.75f };
        for (int i = 0; i < kMost; ++i) {
            note[i] = base * kStep[rng.below(5)];
            len[i] = rng.in(0.14f, 0.26f);
            vowel[i] = rng.below(6);
        }
        len[count - 1] = rng.in(0.5f, 0.95f);                 // the last is held
        note[count - 1] = base * (rng.chance(0.5f) ? 1.0f : 1.25f);
        hz = note[0];
        wait = rng.in(0.1f, 0.5f);
        at = count;
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        t += block;
        if (at >= count) { if (t > wait) { at = 0; t = 0.0f; } }
        else if (t > len[at]) { t = 0.0f; if (++at >= count) wait = rng.chance(0.4f) ? rng.in(0.5f, 0.9f) : rng.in(2.0f, 7.0f) * (1.5f - d.effort); }
        const bool on = at < count;
        const int  k = on ? at : count - 1;
        throat.vowel(vowel[k], 0.06f);
        throat.shape(dt);
        lip.set(3200.0f, 1.0f, dt);
        shake.step(5.2f * block);
        const float aim = note[k] * (1.0f + (k == count - 1 ? 0.012f * shake.sine() - 0.05f * saturate(t - 0.4f) : 0.0f));
        hz += (aim - hz) * 0.09f;
        const float want = on ? (t < 0.035f ? 0.35f : 1.0f) : 0.0f, move = share(16.0f, dt);
        for (int i = 0; i < n; ++i) {
            open += (want - open) * move;
            const float w = rng.white(), x = throat.run(hz, dt, 0.03f * w);
            out[i] = 0.52f * open * (x + 0.05f * lip.band(w));
        }
    }
};

// ---- a playground ---------------------------------------------------------------
// Two children who shout and shriek, the rest further off, and a swing that has
// wanted oil since spring.
struct Playground final : Synth {
    Rng    rng;
    Talker child[3];
    struct Shriek { Phase p; Filter f; float t = 9.0f, len = 1.0f, hz = 900.0f, bend = 0.3f; } shriek;
    Clock  next;
    Phase  swing, creak;
    Pink   pink;
    Filter far1;
    Drift  heave;
    Glide  g;

    Playground(int, uint32_t seed) : rng(seed) {
        for (Talker& t : child) { t.be(rng, rng.in(1.30f, 1.46f), rng.in(290.0f, 400.0f)); t.rate = rng.in(3.2f, 4.8f); }
        next.left = rng.in(0.6f, 2.0f);
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        for (Talker& t : child) t.think(rng, block, dt, 0.3f + 0.5f * d.effort);
        shriek.f.set(3100.0f, 1.6f, dt);
        far1.set(1250.0f + 200.0f * heave.from, 1.3f, dt);
        g.aim(d.effort * (0.35f + 0.25f * heave.run(rng, block * 3.0f)), n);
        for (int i = 0; i < n; ++i) {
            if (next.run(dt)) {
                shriek.t = 0.0f; shriek.len = rng.in(0.35f, 1.0f); shriek.hz = rng.in(780.0f, 1250.0f); shriek.bend = rng.in(-0.25f, 0.45f);
                next.left = rng.in(1.4f, 7.0f) * (1.6f - d.effort);
            }
            float s = 0.0f;
            for (Talker& t : child) s += t.run(rng, dt);
            s *= 0.30f;
            const float w = rng.white();
            if (shriek.t < shriek.len) {
                shriek.t += dt;
                const float u = shriek.t / shriek.len, e = saturate(u * 8.0f) * saturate((1.0f - u) * 4.0f);
                const float inc = shriek.hz * (1.0f + shriek.bend * u) * dt;
                shriek.p.step(inc);
                const float x = e * (sawOf(shriek.p.p, inc) + 0.15f * w);
                s += 0.20f * (x * 0.4f + shriek.f.band(x));
            }
            // The swing's hinge: two squeaks a period, on the way through.
            swing.step(dt / 2.83f);
            const float q = std::fabs(swing.sine()), rub = saturate((q - 0.80f) * 6.0f);
            creak.step((1450.0f + 420.0f * q) * dt);
            out[i] = s + 0.035f * rub * creak.sine() + 0.42f * g.run() * far1.band(pink.run(w));
        }
    }
};

} // namespace

Synth* makePeople(void* room, CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::Murmur:     return put<Murmur>(room, variant, seed);
    case CityVoiceKind::MarketCall: return put<Call>(room, variant, seed);
    case CityVoiceKind::Playground: return put<Playground>(room, variant, seed);
    default:                        return nullptr;
    }
}

} // namespace cityvoice
} // namespace pm
