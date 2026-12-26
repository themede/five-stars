#include "EngineVoice.h"
#include "../core/Math.h"
#include <cmath>
#include <cstring>

namespace pm {
namespace {

using P = EnginePlan;

struct Row {
    P     plan;
    int   n;
    float header, spread, pipe, ring, open, rasp, lump, crackle, deep;
    float hz1, g1, hz2, g2;
    float intake, inHz, cam, ticks, fan, knock, whistle, whistleHz, valve, blower, gear, close, level;
};

// One row a car, in the order of CarKind. What each is modelled on is in
// docs/vehicles/CABINS.md; its engine is the one that car has.
//    plan      n  header spread pipe  ring  open  rasp  lump  crack deep   mouths                    intake Hz  cam   ticks fan  knock  turbo  Hz   valve blow  gear  close level
constexpr Row kCar[] = {
    { P::Inline,  2, 0.0f, .10f, 1.2f, .45f, .55f, .60f, .25f, .00f, .40f,  420, .50f, 1500, .25f,  .35f, 260, .00f, .80f, .80f, .00f, .00f,    0, 0.f, .0f, .00f, .50f, .071f },   // Hatchback: an air cooled twin
    { P::Inline,  4, 0.3f, .08f, 3.0f, .50f, .50f, .55f, .05f, .60f, .50f,  480, .40f, 1600, .30f,  .50f, 240, .00f, .30f, .00f, .00f, .70f, 6500, 1.f, .0f, .00f, .30f, .112f },   // HotHatch
    { P::Banks,   8, 0.2f, .05f, 1.1f, .50f, .80f, .95f, .05f, .50f, .20f,  900, .70f, 2600, .60f,  .70f, 340, .00f, .35f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .80f, .158f },   // Sports: flat plane
    { P::CrossV8, 8, 1.0f, .12f, 2.6f, .50f, .62f, .60f, .35f, .40f, .90f,  330, .50f, 1200, .25f,  .50f, 170, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .25f, .141f },   // Muscle
    { P::Boxer4,  4, 3.2f, .12f, 2.2f, .50f, .75f, .80f, .30f, 1.0f, .60f,  390, .60f, 1500, .40f,  .40f, 220, .00f, .40f, .00f, .00f, .80f, 6000, 0.f, .0f, .80f, .60f, .141f },   // Rally
    { P::Inline,  4, 0.2f, .10f, 3.5f, .35f, .30f, .20f, .10f, .00f, .50f,  260, .30f,  900, .10f,  .20f, 150, .00f, .40f, .00f, .80f, .60f, 5200, 0.f, .0f, .00f, .50f, .071f },   // Van
    { P::Electric,0, 0.0f, .00f, 1.0f, .00f, .00f, .00f, .00f, .00f, .00f,  900, .60f, 2300, .50f,  .00f, 200, .00f, .00f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .50f, .080f },   // EV
    { P::Inline,  6, 0.2f, .05f, 3.2f, .30f, .20f, .15f, .00f, .00f, .35f,  300, .20f,  900, .08f,  .25f, 200, .00f, .12f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .10f, .040f },   // Sedan: a hushed six
    { P::CrossV8, 8, 0.7f, .10f, 3.0f, .45f, .55f, .55f, .15f, .80f, .80f,  300, .50f, 1100, .30f,  .30f, 160, .00f, .25f, .00f, .00f, .40f, 5000, .5f, .0f, .00f, .20f, .106f },   // Wagon: a twin turbo eight
    { P::Inline,  4, 0.3f, .16f, 2.8f, .45f, .42f, .35f, .25f, .00f, .50f,  230, .40f,  800, .20f,  .40f, 130, .00f, .90f, .20f, 1.1f, .30f, 4200, 0.f, .0f, .50f, .80f, .084f },   // SUV: an old farm diesel
    { P::Inline,  4, 0.4f, .14f, 2.4f, .50f, .50f, .30f, .20f, .00f, 1.0f,  150, .60f,  600, .30f,  .50f,  95, .00f, .60f, .20f, 1.2f, .90f, 3600, 0.f, .0f, .00f, .80f, .112f },   // BoxTruck: four big pistons
    { P::Inline,  6, 0.3f, .10f, 1.4f, .40f, .40f, .30f, .10f, .00f, .90f,  130, .50f,  520, .30f,  .40f,  80, .00f, .40f, .90f, .80f, 1.0f, 3000, 0.f, .0f, .00f, .10f, .094f },   // CityBus: a six at the back
    { P::Banks,  12, 0.4f, .07f, 0.9f, .50f, .85f, .90f, .05f, .70f, .25f,  780, .80f, 2200, .60f,  .70f, 300, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .90f, .168f },   // Vortice
    { P::Banks,  12, 0.5f, .08f, 1.2f, .50f, .75f, .80f, .05f, .50f, .30f,  640, .80f, 1850, .50f,  .60f, 250, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .30f, .85f, .150f },   // Arco
    { P::Banks,  12, 0.7f, .16f, 1.6f, .50f, .68f, .75f, .30f, .35f, .35f,  540, .60f, 1600, .50f, 1.30f, 200, .00f, .80f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .90f, .141f },   // Cuneo: twelve on carburettors
    { P::Banks,  10, 0.5f, .08f, 1.3f, .50f, .72f, .85f, .05f, .35f, .25f,  700, .80f, 1950, .50f,  .60f, 280, .00f, .35f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .80f, .133f },   // Saetta
    { P::OddV10, 10, 0.8f, .10f, 1.0f, .50f, .85f, 1.0f, .10f, .90f, .30f,  820, .70f, 2400, .60f,  .60f, 310, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .85f, .158f },   // Tempesta
    { P::Banks,  12, 0.6f, .10f, 2.0f, .50f, .50f, .50f, .15f, .15f, .40f,  430, .60f, 1500, .35f,  .90f, 230, .00f, .70f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .80f, .119f },   // Riviera: a flat twelve
    { P::Banks,  12, 0.1f, .03f, 0.7f, .55f, .95f, 1.0f, .00f, .50f, .10f, 1050, .90f, 3000, .70f,  .80f, 380, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .30f, .95f, .178f },   // Fiamma
    { P::Banks,   8, 0.3f, .06f, 0.8f, .60f, .95f, .85f, .15f, 1.0f, .50f,  520, .70f, 1700, .50f,  .30f, 200, .00f, .40f, .00f, .00f, 1.0f, 5600, 1.f, .0f, .90f, 1.0f, .178f },   // Meridian: a racing eight, turbos
    { P::Banks,  16, 0.9f, .10f, 1.6f, .40f, .60f, .50f, .05f, .30f, .90f,  260, .60f,  980, .35f,  .40f, 140, .00f, .30f, .00f, .00f, 1.1f, 4200, 1.f, .0f, .00f, .80f, .133f },   // Monarque: sixteen and four turbos
    { P::Banks,   6, 0.5f, .12f, 1.1f, .45f, .60f, .65f, .15f, .50f, .50f,  420, .60f, 1350, .40f,  .50f, 190, .00f, .90f, 1.0f, .00f, .70f, 5000,-1.f, .0f, .00f, .40f, .119f },   // Luft75: an air cooled flat six
    { P::CrossV8, 8, 1.0f, .12f, 1.6f, .50f, .82f, .80f, .25f, 1.0f, 1.0f,  290, .70f, 1050, .45f,  .30f, 150, .00f, .25f, .00f, .00f, .30f, 5200, .5f, .0f, .00f, .40f, .168f },   // Falke
    { P::CrossV8, 8, 1.0f, .12f, 2.6f, .50f, .75f, .70f, .30f, .60f, .90f,  360, .60f, 1400, .35f,  .50f, 180, .00f, .30f, .00f, .00f, .00f,    0, 0.f, 1.f, .00f, .30f, .150f },   // Stallion: a blower on it
    { P::CrossV8, 8, 1.4f, .20f, 2.3f, .50f, .80f, .65f, 1.0f, .45f, 1.0f,  250, .60f,  900, .40f,  .90f, 140, .00f, .70f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .50f, .141f },   // Comet: a big cam and a carburettor
    { P::Rotary,  6, 0.3f, .12f, 2.2f, .55f, .80f, 1.0f, .80f, .80f, .30f,  620, .80f, 2100, .60f,  .50f, 260, .00f, .00f, .00f, .00f, .80f, 6800, 1.f, .0f, .00f, .40f, .150f },   // Kairo
    { P::Inline,  6, 0.3f, .07f, 2.9f, .50f, .65f, .60f, .05f, .50f, .60f,  380, .60f, 1250, .35f,  .50f, 200, .00f, .30f, .00f, .00f, .90f, 5800,-1.f, .0f, .00f, .35f, .133f },   // Shiden
    { P::Banks,   6, 0.4f, .08f, 1.3f, .50f, .60f, .80f, .00f, .15f, .25f,  580, .70f, 1850, .50f, 1.00f, 290, .74f, .40f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .90f, .119f },   // Sora: two cams
    { P::Banks,  12, 0.1f, .03f, 3.5f, .20f, .08f, .10f, .00f, .00f, .40f,  220, .20f,  700, .05f,  .15f, 150, .00f, .06f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .00f, .025f },   // Regent: twelve nobody should hear
    { P::Electric,0, 0.0f, .00f, 1.0f, .00f, .00f, .00f, .00f, .00f, .00f, 1200, .60f, 2900, .50f,  .00f, 200, .00f, .00f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .60f, .110f },   // Flux
    { P::Electric,0, 0.0f, .00f, 1.0f, .00f, .00f, .00f, .00f, .00f, .00f,  520, .60f, 1500, .50f,  .00f, 200, .00f, .00f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .40f, .090f },   // Vector
    { P::Inline,  4, 0.2f, .08f, 3.0f, .30f, .22f, .20f, .05f, .00f, .40f,  280, .30f, 1000, .10f,  .20f, 170, .00f, .30f, .00f, .50f, .50f, 5600, 0.f, .0f, .00f, .30f, .063f },   // Summit: a small diesel
};
constexpr int kCars = (int)(sizeof(kCar) / sizeof(kCar[0]));

// The electric ones: how loud the motor is, its whines a turn, the note on purpose.
struct Current { int kind; float motor, poles, hum; };
constexpr Current kCurrent[] = { { 6, .80f, 24.0f, .20f }, { 29, 1.0f, 30.0f, 1.0f }, { 30, 1.0f, 16.0f, .15f } };

// The same by EngineKind, for whatever is not in the fleet. How many cylinders and
// how they fire comes from the spec.
constexpr Row kSort[] = {
    { P::Inline,  4, 0.3f, .08f, 3.0f, .45f, .38f, .40f, .05f, .10f, .45f,  450, .40f, 1500, .20f,  .45f, 230, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .30f, .089f },   // InlineFour
    { P::Inline,  4, 0.3f, .08f, 3.0f, .50f, .50f, .55f, .05f, .60f, .50f,  480, .40f, 1600, .30f,  .50f, 240, .00f, .30f, .00f, .00f, .70f, 6500, 1.f, .0f, .00f, .30f, .112f },   // HotHatch
    { P::Banks,   6, 0.4f, .08f, 2.2f, .50f, .60f, .60f, .05f, .40f, .45f,  460, .50f, 1500, .35f,  .50f, 220, .00f, .30f, .00f, .00f, .60f, 5600, 1.f, .0f, .00f, .40f, .133f },   // V6Turbo
    { P::CrossV8, 8, 1.0f, .12f, 2.6f, .50f, .62f, .60f, .35f, .40f, .90f,  330, .50f, 1200, .25f,  .50f, 170, .00f, .30f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .25f, .141f },   // V8Muscle
    { P::Inline,  4, 0.3f, .12f, 2.6f, .40f, .38f, .25f, .10f, .00f, .75f,  190, .45f,  750, .20f,  .35f, 110, .00f, .50f, .20f, .90f, .80f, 4200, 0.f, .0f, .00f, .60f, .094f },   // Diesel
    { P::Inline,  4, 0.2f, .08f, 0.9f, .50f, .80f, .90f, .10f, .40f, .20f,  720, .70f, 2300, .50f,  .70f, 330, .00f, .60f, .00f, .00f, .00f,    0, 0.f, .0f, .20f, 1.0f, .158f },   // Motorcycle
    { P::Electric,0, 0.0f, .00f, 1.0f, .00f, .00f, .00f, .00f, .00f, .00f,  900, .60f, 2300, .50f,  .00f, 200, .00f, .00f, .00f, .00f, .00f,    0, 0.f, .0f, .00f, .50f, .080f },   // Electric
};
static_assert(sizeof(kSort) / sizeof(kSort[0]) == (size_t)EngineKind::Count, "a row for each");

EngineTone toneOf(const Row& r) {
    EngineTone t;
    t.plan = r.plan; t.cylinders = r.n;
    t.header = r.header; t.spread = r.spread; t.pipe = r.pipe; t.ring = r.ring; t.open = r.open;
    t.rasp = r.rasp; t.lump = r.lump; t.crackle = r.crackle; t.deep = r.deep;
    t.mouthHz[0] = r.hz1; t.mouth[0] = r.g1; t.mouthHz[1] = r.hz2; t.mouth[1] = r.g2;
    t.intake = r.intake; t.intakeHz = r.inHz; t.cam = r.cam; t.ticks = r.ticks; t.fan = r.fan;
    t.knock = r.knock; t.whistle = r.whistle; t.whistleHz = r.whistleHz; t.valve = r.valve;
    t.blower = r.blower; t.gear = r.gear; t.close = r.close; t.level = r.level;
    return t;
}

// ---- when they fire ----
struct Firing {
    int     n = 0;
    float   turn = 720.0f;                      // degrees after which it all repeats
    float   at[kVoiceCylinders] = {};
    uint8_t bank[kVoiceCylinders] = {};
};

Firing firingOf(const EngineTone& t) {
    Firing f;
    if (t.plan == P::Electric) return f;
    f.n = std::min(std::max(t.cylinders, 1), kVoiceCylinders);
    // A face of a rotor burns once in three turns of the shaft.
    if (t.plan == P::Rotary) f.turn = 1080.0f;
    for (int i = 0; i < f.n; ++i) {
        f.at[i] = f.turn * (float)i / (float)f.n;
        f.bank[i] = t.plan == P::Banks || t.plan == P::OddV10 ? (uint8_t)(i & 1) : (uint8_t)0;
    }
    if (t.plan == P::CrossV8 && f.n == 8) {
        static const uint8_t side[8] = { 0, 1, 0, 1, 1, 0, 1, 0 };
        for (int i = 0; i < 8; ++i) f.bank[i] = side[i];
    }
    if (t.plan == P::Boxer4 && f.n == 4) f.bank[2] = f.bank[3] = 1;
    if (t.plan == P::OddV10) for (int i = 1; i < f.n; i += 2) f.at[i] += 18.0f;
    if (t.plan == P::VTwin && f.n == 2) { f.at[1] = 315.0f; f.bank[1] = 1; }
    return f;
}

// ---- parts of a sound ----
struct Rng {
    uint32_t s = 0x2545F491u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float white() { return (float)(int32_t)next() * (1.0f / 2147483648.0f); }
    float unit()  { return (float)(next() >> 8) * (1.0f / 16777216.0f); }
};

// Sine of a phase in turns, 0..1: a parabola bent onto the curve, a tenth of a percent off.
float sine(float p) {
    const float x = p < 0.5f ? p : p - 1.0f;
    const float y = 8.0f * x - 16.0f * x * std::fabs(x);
    return y * (0.775f + 0.225f * std::fabs(y));
}
struct Tone {
    float p = 0.0f;
    float run(float turns) { p += turns; if (p >= 1.0f) p -= std::floor(p); return sine(p); }
};

constexpr float kDt = 1.0f / (float)EngineVoice::kRate;
float share(float hz) { return 1.0f - std::exp(-TWO_PI * hz * kDt); }
float fall(float seconds) { return std::exp(-kDt / seconds); }

struct Pole {
    float y = 0.0f;
    float low(float x, float k)  { return y += (x - y) * k; }
    float high(float x, float k) { y += (x - y) * k; return x - y; }
};

// Second order, its middle may be moved while it rings.
struct Filter {
    float a = 0, b = 0, g = 0, k = 1, n = 0;
    void set(float hz, float q) {
        const float x = PI * clampf(hz * kDt, 1.0e-5f, 0.42f), xx = x * x;
        g = x * (15.0f - xx) / (15.0f - 6.0f * xx);
        k = 1.0f / q;
        n = 1.0f / (1.0f + g * (g + k));
    }
    float low(float x) {
        const float v1 = (a + g * (x - b)) * n, v2 = b + g * v1;
        a = 2.0f * v1 - a; b = 2.0f * v2 - b;
        return v2;
    }
    float band(float x) {
        const float v1 = (a + g * (x - b)) * n, v2 = b + g * v1;
        a = 2.0f * v1 - a; b = 2.0f * v2 - b;
        return k * v1;
    }
};

// Struck iron: rings at its own note.
struct Mode {
    float y1 = 0, y2 = 0, c = 0, r = 0, s = 0;
    void set(float hz, float ring) {
        const float w = TWO_PI * hz * kDt, q = std::exp(-6.9f * kDt / ring);
        c = 2.0f * q * std::cos(w); r = q * q; s = std::sin(w);
    }
    float run(float blow) {
        const float y = c * y1 - r * y2 + blow * s;
        y2 = y1;
        return y1 = y;
    }
};

// Follows a value given once a tick, a small step a sample.
struct Glide {
    float v = 0.0f, d = 0.0f;
    void aim(float to, int n) { d = (to - v) / (float)n; }
    float run() { return v += d; }
};

// Straight up to 0.55, then bends and never reaches one.
float soft(float x) {
    const float a = std::fabs(x);
    if (a <= 0.55f) return x;
    const float d = a - 0.55f, y = 0.55f + d / (1.0f + d * (1.0f / 0.42f));
    return x < 0.0f ? -y : y;
}

constexpr int kTick = 32;                       // samples between two looks at the controls
constexpr int kPipe = 2048, kPipeMask = kPipe - 1;
constexpr float kGas = 520.0f;                  // m/s, sound in hot exhaust
constexpr int kBangs = 4;
constexpr int kTrims = 13;                      // places along the revs where its level is known
struct Trim { float full[kTrims], idle; };
// How the level climbs with the revs, pedal down, and what ticking over is of it all.
float climb(float rev, bool ev) { return ev ? 0.35f + 0.65f * std::sqrt(rev) : 0.40f + 0.60f * rev; }
constexpr float kIdleShare = 0.27f;             // more than in life: a game has a street round it

} // namespace

// ------------------------------------------------------------- the works -----
struct EngineVoice::Works {
    EngineTone t, next;
    Trim   trim, nextTrim;
    bool   swap = false;
    EngineAudio last;
    Firing f;
    Rng    rng;

    // what it follows
    float rpm = 0, rev = 0, gas = 0, boost = 0, drag = 0, spark = 0, alive = 0, crank = 0, inside = 0, loud = 0, wall = 0;
    float duck = 0;                             // 0 while the car is being changed
    float hunt = 0, huntTo = 0, huntT = 1;      // ticking over is never quite steady
    uint32_t pops = 0, dumps = 0;
    float pulled = 0.0f, sinceLift = 10.0f, shotLeft = 0.0f, rpmWas = 0.0f, shiftHold = 0.0f;
    bool  camOn = false;
    float cam = 0;

    // the cylinders
    float cycle = 0, inc = 0;
    float was[kVoiceCylinders] = {}, at[kVoiceCylinders] = {}, part[kVoiceCylinders] = {}, back[kVoiceCylinders] = {};
    float blow[kVoiceCylinders] = {};
    int   late[kVoiceCylinders] = {}, header[kVoiceCylinders] = {};
    float turns = 2.0f;                         // of the crank in one cycle
    float lean = 1.0f;                          // what reaches the ear of the farther pipe

    // the exhausts
    float in[2][kPipe] = {}, line[2][kPipe] = {}, tail[2][kPipe] = {};
    int   w = 0, trip[2] = { 200, 200 }, box[2] = { 80, 90 }, banks = 1;
    Pole  damp[2], hiss[2], steady[2], dcOut[2], edge[2];
    Filter silencer[2], mouth[2], cabin[2];
    Pole  deepLow, rumble;
    struct Bang { float v = 0, push = 0, keep = 0; int bank = 0; } bang[kBangs];
    int   nextBang = 0;

    // the rest
    Filter airbox, runner, tick, fanNoise, whoosh, sneeze, housing[2];
    float tickPhase = 0, tickV = 0, tickTo = 0;
    float knockTo = 0;
    Mode  iron[3];
    Tone  turbo, turbo2, blade, lobe, lobe2, tooth, tooth2, starter, starter2, starter3;
    Tone  whine[5], pad[4];
    float air = 0, airT = 0, airWas = 0, airPhase = 0, wander = 0;
    Pole  wallL, wallR, level[2];
    Glide gPump, gRasp, gIntake, gTick, gKnock, gWhistle, gWhoosh, gBlow, gGear, gFan, gMouth, gOut, gIn, gLeak, gDeep,
          gAir, gStart, gMotor, gCarrier, gHum, gRise, gPower;

    void begin(const EngineTone& tone, const Trim& known) {
        t = tone;
        trim = known;
        f = firingOf(t);
        rng.s = 0x2545F491u ^ ((uint32_t)(t.cylinders * 977 + (int)(t.pipe * 1000.0f) * 31 + (int)t.mouthHz[0]) * 2654435761u);
        if (!rng.s) rng.s = 1;
        turns = f.turn / 360.0f;
        banks = 1;
        for (int i = 0; i < f.n; ++i) if (f.bank[i]) banks = 2;
        for (int i = 0; i < f.n; ++i) {
            at[i] = f.at[i] / f.turn;
            part[i] = 1.0f + t.spread * rng.white();
            // Whoever fires close behind another in the same pipe pushes against it.
            float gap = f.turn;
            for (int j = 0; j < f.n; ++j) {
                if (j == i || f.bank[j] != f.bank[i]) continue;
                float g = f.at[i] - f.at[j];
                if (g < 0.0f) g += f.turn;
                gap = std::min(gap, g);
            }
            back[i] = 1.0f - 0.75f * std::exp(-gap / 85.0f);
            const float longer = t.plan == P::Boxer4 ? (float)f.bank[i] : rng.unit();
            header[i] = (int)(t.header * 0.001f * EngineVoice::kRate * longer) + 1;
            blow[i] = 0.0f; late[i] = header[i];
            was[i] = 0.0f;                      // nobody fires until his turn comes round
        }
        float most = 0.0f;
        for (int i = 0; i < f.n; ++i) most = std::max(most, back[i]);
        for (int i = 0; i < f.n; ++i) back[i] /= most;

        // From dead behind and with both pipes alike a cross plane eight would add up to
        // an even one: each side is the other half a cycle later. Nobody stands there.
        const bool uneven = t.plan == P::CrossV8 || t.plan == P::OddV10 || t.plan == P::VTwin;
        lean = uneven ? 0.52f : 0.93f;
        const float round = 2.0f * t.pipe / kGas * (float)EngineVoice::kRate;
        trip[0] = std::min(std::max((int)round, 24), kPipe - 64);
        trip[1] = std::min(std::max((int)(round * (uneven ? 1.13f : 1.02f)), 25), kPipe - 64);
        box[0] = std::min((int)(round * 0.37f) + 20, kPipe - 64);
        box[1] = std::min((int)(round * (uneven ? 0.41f : 0.38f)) + 21, kPipe - 64);
        std::memset(in, 0, sizeof(in)); std::memset(line, 0, sizeof(line)); std::memset(tail, 0, sizeof(tail));

        for (int i = 0; i < 2; ++i) mouth[i].set(t.mouthHz[i], i ? 2.6f : 2.0f);
        for (int i = 0; i < 2; ++i) housing[i].set(t.mouthHz[i], 1.6f);
        airbox.set(t.intakeHz, 2.2f);
        runner.set(t.intakeHz * 2.7f, 2.6f);
        tick.set(t.knock > 0.0f ? 2500.0f : 3600.0f, 1.1f);
        whoosh.set(std::max(t.whistleHz * 0.45f, 400.0f), 0.8f);
        // The bigger the engine the lower its iron rings.
        const float size = clampf(t.intakeHz / 150.0f, 0.62f, 1.15f);
        iron[0].set(960.0f * size, 0.010f); iron[1].set(1720.0f * size, 0.008f); iron[2].set(3050.0f * size, 0.005f);

        rpm = rpmWas = 0; alive = 0; gas = 0; rev = 0; boost = 0; spark = 0; crank = 0;
        pulled = 0.0f; sinceLift = 10.0f; shiftHold = 0.0f; air = 0; airWas = 0; camOn = false; cam = 0;
        tickV = tickTo = knockTo = 0;
        for (Bang& b : bang) b = Bang();
    }

    void shoot(float power) {
        Bang& b = bang[nextBang];
        nextBang = (nextBang + 1) % kBangs;
        b.push += power;
        b.bank = banks > 1 ? (int)(rng.next() >> 31) : 0;
        b.keep = fall(lerpf(0.0022f, 0.0060f, rng.unit()));
    }

    // A cylinder's exhaust valve opens.
    void fire(int c, bool cut) {
        const float idle = 1.0f - saturate(rev * 5.0f);
        const float lift = saturate(1.0f - gas * 6.0f) * saturate(rev * 4.0f);
        float p = (0.30f + 0.70f * gas) * lerpf(1.0f, back[c], 0.45f + 0.55f * gas) * part[c];
        p *= 1.0f + rng.white() * (0.11f + 0.10f * lift + 0.30f * t.lump * idle);
        if (rng.unit() < 0.15f * t.lump * idle) p *= 0.12f;                 // it missed
        // Pedal up at speed: no fuel, except what dribbles in and burns when it likes.
        if (lift > 0.0f) p *= lerpf(1.0f, rng.unit() < 0.12f + 0.30f * t.crackle ? 0.4f + 1.4f * rng.unit() : 0.42f, lift);
        p *= spark;
        if (cut) p *= rng.unit() < 0.2f ? 0.4f : 0.02f;
        blow[c] = p;
        late[c] = header[c] + (int)(rng.unit() * (3.0f + (0.05f + t.lump) * idle * 57.0f));
        knockTo += (0.55f + 0.45f * rng.unit()) * (0.35f + 0.65f * spark);
    }

    void burning(const EngineAudio& a, float* l, float* r, int n);
    void electric(float* l, float* r, int n);
    static Trim listen(const EngineTone& tone);
    void tickOver(const EngineAudio& a, float wantIn, float wantLoud, float wantWall, float* l, float* r, int n);
};

// Pipes and silencers favour some notes, so on its own an engine can be louder at 3000
// than at 6000. It is run once at a dozen places with nobody by, as the ear hears it (the
// lowest octaves count for less), and what each place lacks is written down.
Trim EngineVoice::Works::listen(const EngineTone& tone) {
    auto w = std::make_unique<Works>();
    Trim flat;
    for (float& f : flat.full) f = 1.0f;
    flat.idle = 1.0f;
    EngineTone one = tone;
    one.level = 0.12f;                          // well under where soft() begins to bend
    w->begin(one, flat);
    const bool ev = w->f.n == 0;
    const float k = share(250.0f);
    auto run = [&](float rev, float gas) {
        EngineAudio a;
        a.rpm = lerpf(tone.idleRpm, tone.topRpm, rev); a.rpmNorm = rev;
        a.load = a.throttle = gas;
        a.boost = tone.whistle > 0.0f ? gas * saturate(rev * 2.5f) : 0.0f;
        float l[kTick], r[kTick];
        double e = 0;
        Pole a1, b1;
        // Ten turns of a slow engine, a twentieth of a second of a fast one.
        const int settle = 1200, n = std::max(1800, (int)(0.9e6f / std::max(a.rpm, 300.0f)));
        for (int i = 0; i < settle + n; i += kTick) {
            w->tickOver(a, 0, 0, 0, l, r, kTick);
            for (int j = 0; j < kTick; ++j) {
                const float x = a1.high(l[j], k), y = b1.high(r[j], k);
                if (i >= settle) e += 0.5 * ((double)x * x + (double)y * y);
            }
        }
        return (float)std::sqrt(e / n) / one.level;
    };
    Trim t;
    for (int i = 0; i < kTrims; ++i) {
        const float rev = (float)i / (float)(kTrims - 1);
        t.full[i] = clampf(climb(rev, ev) / std::max(run(rev, 1.0f), 1.0e-4f), 0.1f, 40.0f);
    }
    if (ev) { t.full[0] = t.full[1]; t.idle = t.full[1]; }
    else t.idle = clampf(kIdleShare / std::max(run(0.0f, 0.12f), 1.0e-4f), 0.1f, 40.0f);
    return t;
}

// One tick: look at what the engine is doing, then make the samples of it.
void EngineVoice::Works::tickOver(const EngineAudio& now, float wantIn, float wantLoud, float wantWall, float* l, float* r, int n) {
    const float dt = (float)n * kDt;
    auto go = [dt](float& v, float to, float seconds) { v += (to - v) * (1.0f - std::exp(-dt / seconds)); };

    if (swap && duck <= 0.0f) { begin(next, nextTrim); swap = false; pops = now.pops; dumps = now.dumps; }
    // While the old car fades it runs on as it last did, not on the revs of the new one.
    if (!swap) last = now;
    const EngineAudio& a = last;
    duck = saturate(duck + (swap ? -dt / 0.02f : dt / 0.03f));

    const bool ev = f.n == 0;
    if (alive <= 0.0f) { rpm = a.rpm; rev = saturate(a.rpmNorm); }
    go(rpm, a.rpm, 0.010f);
    go(rev, saturate(a.rpmNorm), 0.020f);
    // Turned freely an engine has no load, but its throttle is open all the same.
    const float open = a.throttle < 0.0f ? a.load : std::max(a.load, 0.80f * a.throttle);
    const float gasTo = saturate(open);
    // The pipe is full of what it was pulling with a moment ago.
    pulled = std::max(gas, pulled * std::exp(-dt / 0.35f));
    if (gasTo < 0.12f && pulled > 0.40f) { sinceLift = 0.0f; pulled = 0.0f; }
    sinceLift += dt;
    go(gas, gasTo, gasTo > gas ? 0.018f : 0.030f);
    go(boost, saturate(a.boost), 0.060f);
    go(drag, saturate(a.drag), 0.040f);
    go(spark, a.firing && !a.cranking ? 1.0f : 0.0f, 0.004f);
    go(crank, a.cranking ? 1.0f : 0.0f, 0.012f);
    go(inside, wantIn, 0.080f);
    go(loud, wantLoud, 0.080f);
    go(wall, wantWall, 0.060f);
    alive = ev ? saturate(rpm / 260.0f) : saturate((rpm - 70.0f) / 160.0f);
    if (alive < 1.0e-3f) alive = 0.0f;

    if (alive <= 0.0f && crank < 1.0e-3f && gOut.v < 1.0e-4f) {
        std::memset(l, 0, sizeof(float) * (size_t)n);
        std::memset(r, 0, sizeof(float) * (size_t)n);
        pops = a.pops; dumps = a.dumps;
        gOut.v = 0.0f;
        return;
    }

    huntT += dt * 3.1f;
    if (huntT >= 1.0f) { hunt = huntTo; huntTo = rng.white(); huntT -= 1.0f; }
    wander = lerpf(hunt, huntTo, smoothstep01(huntT));

    if (ev) electric(l, r, n); else burning(a, l, r, n);

    // ---- where it is heard from ----
    // The bulkhead, the glass and the carpet: the top goes and the hull hums along.
    for (int i = 0; i < 2; ++i) cabin[i].set(lerpf(430.0f, 1350.0f, t.close) * (1.0f + 0.6f * loud), 0.75f);
    const float dull = share(lerpf(17000.0f, 520.0f, std::sqrt(wall)));
    gIn.aim(inside, n);
    const float along = rev * (float)(kTrims - 1);
    const int   place = std::min((int)along, kTrims - 2);
    const float even = lerpf(trim.full[place], trim.full[place + 1], along - (float)place);
    const float low = 1.0f - rev;
    gOut.aim(t.level * lerpf(even, trim.idle, low * low * low * low * saturate(1.0f - 1.6f * gas)) * duck * std::max(alive, crank) * (1.0f + 0.55f * loud), n);
    const float leak = 0.04f + 0.13f * t.close, room = 0.43f + 0.10f * t.close;
    for (int i = 0; i < n; ++i) {
        const float k = gIn.run(), g = gOut.run();
        const float hum = 0.35f * rumble.low(l[i] + r[i], 0.0115f);
        float x = lerpf(l[i], room * (cabin[0].low(l[i]) + hum) + leak * l[i], k);
        float y = lerpf(r[i], room * (cabin[1].low(r[i]) + hum) + leak * r[i], k);
        x = wallL.low(x, dull); y = wallR.low(y, dull);
        l[i] = level[0].high(soft(x * g), 0.0014f);
        r[i] = level[1].high(soft(y * g), 0.0014f);
    }
}

void EngineVoice::Works::burning(const EngineAudio& a, float* l, float* r, int n) {
    const float dt = (float)n * kDt;
    const float idle = 1.0f - saturate(rev * 5.0f);
    const float free = saturate(t.open + loud * (1.0f - t.open) * 0.60f);
    const float bite = saturate(t.crackle + (t.knock > 0.0f ? 0.0f : 0.55f * loud));
    const float lift = saturate(1.0f - gas * 6.0f) * saturate((rev - 0.12f) * 3.0f);

    // ---- shots in the pipe ----
    if (a.pops != pops) {
        // What the physics counted: the limiter, and late fuel.
        if (a.pops > pops) shoot((0.15f + 3.0f * bite) * (0.8f + 0.4f * rng.unit()));
        pops = a.pops;
    }
    if (lift > 0.0f && sinceLift < 2.2f && bite > 0.0f) {
        shotLeft -= dt * lift * bite * bite * 26.0f * (1.0f - sinceLift / 2.2f);
        if (shotLeft <= 0.0f) {
            shotLeft = -std::log(std::max(rng.unit(), 1.0e-3f));
            shoot((0.6f + 3.2f * rng.unit() * rng.unit()) * bite);
        }
    }
    // Revs falling with the pedal down: it has changed up, and burps.
    shiftHold -= dt;
    if (gas > 0.55f && rpmWas > 1.04f * rpm && rev > 0.25f && shiftHold <= 0.0f && bite > 0.25f) {
        shoot(2.2f * bite);
        shiftHold = 0.4f;
    }
    rpmWas += (rpm - rpmWas) * (1.0f - std::exp(-dt / 0.050f));

    // ---- the dump valve, or the want of one ----
    airWas = std::max(airWas * std::exp(-dt / 0.35f), boost);
    if (a.dumps != dumps) {
        if (a.dumps > dumps && t.valve != 0.0f && t.whistle > 0.0f) { air = std::max(airWas, 0.35f); airT = 0.0f; }
        dumps = a.dumps;
    }
    if (air > 0.0f) {
        airT += dt;
        air *= std::exp(-dt / (t.valve > 0.0f ? 0.11f : 0.17f));
        if (air < 1.0e-3f) air = 0.0f;
        sneeze.set(t.valve > 0.0f ? lerpf(5200.0f, 1500.0f, saturate(airT / 0.28f)) : lerpf(2400.0f, 1300.0f, saturate(airT / 0.4f)), 0.9f);
    }
    const float flutter = t.valve < 0.0f ? lerpf(31.0f, 17.0f, saturate(airT / 0.45f)) * kDt : 0.0f;

    // ---- a second cam ----
    if (t.cam > 0.0f) {
        camOn = camOn ? rev > t.cam - 0.05f : rev > t.cam;
        cam += ((camOn ? gas : 0.0f) - cam) * (1.0f - std::exp(-dt / 0.03f));
    }

    // ---- levels ----
    const float turn = rpm / 60.0f, cps = turn / turns;             // turns and cycles a second
    const float unsteady = 1.0f + wander * (0.0014f + idle * (0.006f + 0.045f * t.lump));
    const float incTo = cps * unsteady * kDt, incStep = (incTo - inc) / (float)n;
    if (inc <= 0.0f) inc = incTo;
    const float power = 0.40f + 0.60f * rev;
    const float cyl = 1.0f / turns * 2.0f;                          // pulses are told in a four stroke's angles
    const float rise = std::max(lerpf(24.0f, 7.0f, saturate(0.25f * t.rasp + 0.75f * gas * (0.4f + 0.6f * t.rasp))) / 720.0f * cyl, 4.0f * incTo);
    gRise.aim(std::min(rise, 0.0011f * cps), n);
    gPump.aim((0.05f + 0.05f * rev + 0.16f * lift) * (0.4f + 0.6f * free), n);
    gRasp.aim((0.18f + 0.30f * lift + 0.22f * idle + (0.85f + 0.5f * loud) * gas * t.rasp) * (0.5f + 0.5f * free), n);
    gLeak.aim(0.03f + (0.42f * free * free + 0.22f * loud) * (0.4f + 0.6f * gas), n);
    gDeep.aim(t.deep * (0.9f + 0.4f * gas) * (1.0f - 0.3f * loud), n);
    gMouth.aim((0.25f + 0.75f * gas) * (0.25f + 0.75f * rev + 0.35f * idle) * (0.30f + 0.70f * free) * (1.0f + 0.5f * cam + 0.5f * loud), n);
    gIntake.aim(t.intake * std::pow(gas, 1.3f) * (0.35f + 0.65f * rev) * (1.0f + 0.9f * cam), n);
    gTick.aim(t.ticks * (0.075f + 0.060f * rev), n);
    gKnock.aim(t.knock * (0.24f + 0.15f * gas + 0.10f * rev), n);
    const float whistleHz = t.whistleHz * (0.28f + 0.72f * std::sqrt(boost)) * (1.0f + 0.012f * wander);
    const float spun = t.whistle * boost * (0.25f + 0.75f * boost);
    gWhistle.aim(0.050f * spun, n);
    gWhoosh.aim(0.070f * spun * (0.25f + 0.75f * gas), n);
    gBlow.aim(0.085f * t.blower * (0.18f + 0.82f * gas) * (0.12f + 0.88f * rev), n);
    gGear.aim(0.050f * t.gear * (0.30f + 0.70f * std::max(gas, drag)) * rev, n);
    gFan.aim(0.10f * t.fan * (0.30f + 0.70f * rev), n);
    gAir.aim(0.42f * air * std::fabs(t.valve), n);
    gStart.aim(0.16f * crank, n);
    gPower.aim(power, n);

    const float fc = 330.0f * std::exp2(3.8f * free) * (0.60f + 0.35f * gas + 0.65f * rev * (0.4f + 0.6f * gas)) * (1.0f + 0.35f * cam);
    for (int b = 0; b < banks; ++b) silencer[b].set(fc * (b ? 0.94f : 1.0f), 0.8f);
    fanNoise.set(330.0f + 0.14f * rpm, 0.9f);

    const float echo = -(0.14f + 0.50f * t.ring) * (1.0f + 0.15f * loud);
    const float kDamp = share(1100.0f + 1800.0f * free), kHiss = share(700.0f), kDc = share(24.0f), kEdge = share(3200.0f + 5000.0f * free);
    const float drive = 1.0f + (0.8f + 1.9f * t.rasp) * gas * (0.6f + 0.4f * free), even = 1.0f / std::sqrt(drive);
    // The valve is open for 235 degrees, but what is behind it is gone in 22 ms.
    const float w2 = 235.0f / 720.0f * cyl, empty = std::min(w2, 0.022f * cps + rise);
    const float soft4 = 0.75f - 0.60f * gas * (0.5f + 0.5f * t.rasp);     // with the pedal down it is over sooner
    const float kKnock = share(2600.0f), kBang = share(2600.0f), tickFall = fall(0.0011f), kTickUp = share(5000.0f);
    const float tickInc = 2.0f * (float)f.n;
    const float whistleTurn = whistleHz * kDt, bladeTurn = turn * 1.7f * 11.0f * kDt;
    const float lobeTurn = turn * 11.6f * kDt, toothTurn = turn * 19.0f * kDt;
    const float startTurn = turn * 118.0f * kDt;
    const float bare = 0.06f + 0.34f * free;
    const bool  cut = a.limiter;

    for (int i = 0; i < n; ++i) {
        inc += incStep;
        cycle += inc;
        if (cycle >= 1.0f) cycle -= 1.0f;
        const float noise = rng.white(), noise2 = rng.white();
        const float r0 = gRise.run(), down = 1.0f / (empty - r0), up = 1.0f / r0, pump = gPump.run();

        // ---- the valves ----
        float swallow = 0.0f;
        for (int c = 0; c < f.n; ++c) {
            float x = cycle - at[c];
            if (x < 0.0f) x += 1.0f;
            if (x < was[c]) fire(c, cut);
            was[c] = x;
            if (x >= w2) continue;
            float s;
            if (x < r0) { const float q = x * up; s = q * q * (3.0f - 2.0f * q); }
            else { const float q = std::max(1.0f - (x - r0) * down, 0.0f), q2 = q * q, q4 = q2 * q2; s = q4 * (soft4 + (1.0f - soft4) * q4); }
            const float v = x * (1.0f / w2), hump = 16.0f * v * v * (1.0f - v) * (1.0f - v);
            in[f.bank[c]][(w + late[c]) & kPipeMask] += blow[c] * s + pump * part[c] * hump;
            swallow += part[c] * hump;
        }

        // ---- the shots: deep down the pipe, and the crack of it straight out of the end ----
        float crack[2] = { 0.0f, 0.0f };
        for (Bang& b : bang) {
            if (b.push < 1.0e-4f && b.v < 1.0e-4f) continue;
            const float d = b.push * kBang;
            b.v += d; b.push -= d;
            const float s = b.v * (0.75f + 1.1f * noise2);
            in[b.bank][w] += s;
            crack[b.bank] += s;
            b.v *= b.keep;
        }

        // ---- the pipes ----
        const float tear = gRasp.run(), leak = gLeak.run(), amp = gPower.run();
        float out[2] = { 0.0f, 0.0f }, raw = 0.0f;
        for (int b = 0; b < banks; ++b) {
            float x = in[b][w];
            in[b][w] = 0.0f;
            x *= amp * (1.0f + tear * hiss[b].high(b ? noise2 : noise, kHiss));
            const float y = x + echo * damp[b].low(line[b][(w - trip[b]) & kPipeMask], kDamp);
            line[b][w] = y;
            float e = line[b][(w - trip[b] / 2) & kPipeMask] * drive;
            // A hot wave steepens on its way: the crest is bent more than the trough.
            e = e > 0.0f ? e / (1.0f + 0.55f * e) : e / (1.0f - 0.95f * e);
            e = steady[b].high(e * even, kDc);
            raw += b ? e * lean : e;
            const float m = silencer[b].low(e) + leak * edge[b].low(e, kEdge);
            tail[b][w] = m;
            out[b] = m + bare * crack[b] + 0.38f * tail[b][(w - box[b]) & kPipeMask];
        }
        w = (w + 1) & kPipeMask;
        if (banks == 1) out[1] = out[0];
        else out[1] *= lean;

        const float sing = gMouth.run() * (t.mouth[0] * mouth[0].band(raw) + t.mouth[1] * mouth[1].band(raw));
        float mid = gDeep.run() * 1.5f * deepLow.low(out[0] + out[1], 0.0150f) * 0.5f + sing;

        // ---- in at the front ----
        const float gulp = gIntake.run();
        if (gulp > 1.0e-4f) {
            const float s = swallow * (1.0f + 0.35f * noise) - 0.5f;
            mid += gulp * (0.85f * airbox.band(s) + 0.55f * runner.band(s));
        }

        // ---- iron ----
        tickPhase += inc * tickInc;
        if (tickPhase >= 1.0f) { tickPhase -= 1.0f; tickTo += 0.35f + 0.65f * rng.unit(); }
        { const float d = tickTo * kTickUp; tickV += d; tickTo -= d; tickV *= tickFall; }
        mid += gTick.run() * tickV * 2.4f * tick.band(noise2);
        { const float d = knockTo * kKnock; knockTo -= d;
          const float g = gKnock.run();
          if (g > 1.0e-5f) mid += g * (0.75f * iron[0].run(d) + 0.95f * iron[1].run(d) + 0.60f * iron[2].run(d)); }

        // ---- what spins ----
        if (t.whistle > 0.0f) {
            const float g = gWhistle.run(), s = turbo.run(whistleTurn);
            mid += g * (s + 0.22f * turbo2.run(whistleTurn * 1.51f)) + gWhoosh.run() * whoosh.band(noise);
            const float ga = gAir.run();
            if (ga > 1.0e-5f) {
                float gate = 1.0f;
                if (flutter > 0.0f) { airPhase += flutter; if (airPhase >= 1.0f) airPhase -= 1.0f; gate = sq(0.5f + 0.5f * sine(airPhase)) * 1.7f; }
                mid += ga * gate * sneeze.band(noise);
            }
        }
        if (t.blower > 0.0f) mid += gBlow.run() * (lobe.run(lobeTurn) + 0.55f * lobe2.run(2.0f * lobeTurn));
        if (t.gear > 0.0f) mid += gGear.run() * (tooth.run(toothTurn) + 0.45f * tooth2.run(1.53f * toothTurn));
        if (t.fan > 0.0f) {
            const float s = 0.6f + 0.4f * blade.run(bladeTurn);
            mid += gFan.run() * (s * fanNoise.band(noise2) + 0.16f * s);
        }
        if (crank > 1.0e-3f) {
            // The starter labours up every compression.
            const float up2 = 0.62f + 0.38f * sine(wrap01(cycle * (float)f.n));
            mid += gStart.run() * up2 * (starter.run(startTurn) + 0.5f * starter2.run(2.0f * startTurn) + 0.35f * starter3.run(3.02f * startTurn) + 0.25f * noise);
        }

        // Two pipes a metre and a half apart.
        const float s0 = out[0] * 0.62f + out[1] * 0.38f, s1 = out[0] * 0.38f + out[1] * 0.62f;
        l[i] = dcOut[0].high(s0 + mid, kDc);
        r[i] = dcOut[1].high(s1 + mid, kDc);
    }
}

// Nothing burns. The rotor pulls at the stator so many times a turn, the reduction
// gear sings, and the inverter chops the current: all of it with the current, and
// nothing at all at a standstill.
void EngineVoice::Works::electric(float* l, float* r, int n) {
    const float rps = rpm / 60.0f, amps = saturate(std::max(gas, 1.35f * drag));
    const float start = saturate(rps / 6.0f), fast = saturate(rps / 215.0f);
    gMotor.aim(0.30f * t.motor * start * (0.10f + 0.90f * amps) * (0.30f + 0.70f * fast), n);
    gCarrier.aim(0.022f * t.motor * start * amps * (1.0f - 0.75f * fast), n);
    gHum.aim(0.17f * t.hum * start * (0.30f + 0.70f * amps) * (0.5f + 0.5f * fast), n);
    gWhoosh.aim(0.05f * t.motor * fast * (0.4f + 0.6f * amps), n);
    whoosh.set(700.0f + 9.0f * rps, 0.7f);
    const float orders[5] = { t.poles / 3.0f, t.poles, t.poles * 0.875f, t.poles * 2.0f, t.poles * 0.29f };
    static const float much[5] = { 0.55f, 0.60f, 0.42f, 0.14f, 0.40f };
    float step[5], amt[5];
    for (int i = 0; i < 5; ++i) {
        const float hz = orders[i] * rps;
        step[i] = hz * kDt;
        amt[i] = much[i] * saturate((15000.0f - hz) / 6000.0f);     // over what an ear or a speaker has
    }
    const float base = 52.0f + 0.85f * rps, chop = (8200.0f + 140.0f * wander) * kDt, side = 2.0f * t.poles / 6.0f * rps * kDt;
    static const float chord[4] = { 1.0f, 1.5f, 2.003f, 3.01f };
    for (int i = 0; i < n; ++i) {
        float s = 0.0f;
        for (int k = 0; k < 5; ++k) s += amt[k] * whine[k].run(step[k]);
        // The housing answers best where it rings.
        s = 0.42f * s + t.mouth[0] * housing[0].band(s) + t.mouth[1] * housing[1].band(s);
        const float noise = rng.white();
        float x = gMotor.run() * s + gWhoosh.run() * whoosh.band(noise);
        x += gCarrier.run() * starter.run(chop) * (0.4f + 0.6f * starter2.run(side));
        const float gh = gHum.run();
        float a = 0.0f, b = 0.0f;
        for (int k = 0; k < 4; ++k) {
            const float v = pad[k].run(base * chord[k] * kDt) * (1.0f - 0.18f * (float)k);
            (k & 1 ? b : a) += v;
        }
        l[i] = x + gh * (a + 0.6f * b);
        r[i] = x + gh * (0.6f * a + b);
    }
}

// --------------------------------------------------------------- outside -----
EngineTone engineTone(const EngineSpec& s) {
    const int k = (int)s.kind;
    EngineTone t = toneOf(kSort[k >= 0 && k < (int)EngineKind::Count ? k : 0]);
    t.idleRpm = s.idleRpm; t.topRpm = s.limiterRpm;
    if (s.layout == EngineLayout::None) {
        t = toneOf(kSort[(int)EngineKind::Electric]);
        t.idleRpm = s.idleRpm; t.topRpm = s.limiterRpm;
        t.motor = 0.8f; t.hum = 0.1f;
        return t;
    }
    t.cylinders = std::max(s.cylinders, 1);
    switch (s.layout) {
    case EngineLayout::V:       t.plan = P::Banks; break;
    case EngineLayout::CrossV8: t.plan = P::CrossV8; break;
    case EngineLayout::VTwin:   t.plan = P::VTwin; t.lump = 0.45f; t.deep = 0.9f; t.mouthHz[0] = 260.0f; t.mouthHz[1] = 900.0f; break;
    default:                    t.plan = P::Inline; break;
    }
    if (s.boostMax <= 0.0f) t.whistle = 0.0f;
    // Six litres in six pots speak lower than two in four.
    if (s.kind == EngineKind::Diesel && s.cylinders >= 6) { t.mouthHz[0] = 130.0f; t.mouthHz[1] = 540.0f; t.intakeHz = 80.0f; t.whistleHz = 3000.0f; }
    return t;
}

EngineTone carTone(int kind, const EngineSpec& s) {
    if (kind < 0 || kind >= kCars) return engineTone(s);
    const bool ev = kCar[kind].plan == P::Electric;
    if (ev != (s.layout == EngineLayout::None)) return engineTone(s);
    EngineTone t = toneOf(kCar[kind]);
    t.idleRpm = s.idleRpm; t.topRpm = s.limiterRpm;
    for (const Current& c : kCurrent)
        if (c.kind == kind) { t.motor = c.motor; t.poles = c.poles; t.hum = c.hum; }
    return t;
}

int carToneCount() { return kCars; }

const char* enginePlanName(EnginePlan p) {
    static const char* const n[] = { "inline", "banks", "cross V8", "boxer 4", "odd V10", "rotary", "V twin", "electric" };
    static_assert(sizeof n / sizeof n[0] == (size_t)EnginePlan::Count, "a name for each");
    return (size_t)p < (size_t)EnginePlan::Count ? n[(size_t)p] : "?";
}

float toneFiringHz(const EngineTone& t, float rpm) {
    const Firing f = firingOf(t);
    return f.n ? rpm / 60.0f * 360.0f / f.turn * (float)f.n : 0.0f;
}

EngineVoice::EngineVoice() : m_works(std::make_unique<Works>()) { fit(m_tone); reset(); }
EngineVoice::~EngineVoice() = default;

void EngineVoice::fit(const EngineTone& t) {
    m_kind = -1;
    m_tone = t;
    m_works->next = t;
    m_works->nextTrim = Works::listen(t);
    m_works->swap = true;
}

void EngineVoice::fit(int kind, const EngineSpec& s) {
    const float key[6] = { (float)(int)s.kind, (float)(int)s.layout, (float)s.cylinders, s.boostMax > 0.0f ? 1.0f : 0.0f, s.idleRpm, s.limiterRpm };
    if (kind == m_kind && std::memcmp(key, m_key, sizeof(key)) == 0) return;
    fit(carTone(kind, s));
    m_kind = kind;
    std::memcpy(m_key, key, sizeof(key));
}

void EngineVoice::render(float* l, float* r, int n) {
    for (int i = 0; i < n; i += kTick)
        m_works->tickOver(m_now, m_inside, m_loud, m_wall, l + i, r + i, std::min(kTick, n - i));
}

void EngineVoice::reset() {
    // What was asked for last, whether it had come to play yet or not.
    const Trim level = m_works->swap ? m_works->nextTrim : m_works->trim;
    m_works = std::make_unique<Works>();
    m_works->begin(m_tone, level);
}

} // namespace pm
