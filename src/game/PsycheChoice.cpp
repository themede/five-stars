// PsycheChoice.cpp - what one could do about it, and what speaks for it. Every line of the table
// is one thing to do about one kind of event: how likely it is for anybody, which traits
// push towards it and which away, what fright and anger do to it, and how many may do it at once.
// The best sum wins; the largest summands are the reasons, and can be read (Psyche::about).
#include "Psyche.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
using W = PsyWhat;
using A = PsyAct;
using T = PsyTrait;
constexpr uint32_t on(W w) { return 1u << (int)w; }
template <class... R> constexpr uint32_t on(W w, R... r) { return on(w) | on(r...); }
constexpr uint32_t W0 = 0xFFFFFFFFu, kHurt = on(W::Down, W::Crash), kGuns = on(W::Shot, W::Gun, W::Threat);

struct Pull { T t; float w; };
struct Option {
    uint32_t when;
    A        act;
    float    base;
    std::vector<Pull> pulls;
    float    fear, anger, regard;        // what a full measure of each adds
    float    far_;                       // taken off for every ten metres
    int      most;                       // at once, in one scene; 0: any number
};

const std::vector<Option>& options() {
    static const std::vector<Option> o = {
    // ---- what only a few would think of: far down for everybody, and kOwn lifts it for them ----
    { on(W::Down), A::Comfort,    -1.0f, { { T::Kind, .15f } }, -0.30f, 0, 0, 0.10f, 1 },
    { on(W::Down), A::Freeze,     -1.0f, { { T::Nervy, .15f } }, 0, 0, 0, 0.05f, 3 },
    { on(W::Crash), A::Freeze,    -1.0f, { { T::Nervy, .15f } }, 0, 0, 0, 0.05f, 3 },
    { on(W::Crash), A::Pray,      -1.0f, { { T::Nervy, .15f } }, 0, 0, 0, 0.05f, 2 },
    { on(W::Fist), A::Advise,     -1.0f, { { T::Patient, .15f } }, -0.30f, 0, 0, 0.10f, 1 },
    { on(W::Bump), A::Ask,        -1.0f, { { T::Sociable, .15f } }, -0.30f, -0.3f, 0, 0, 0 },
    { on(W::Bump), A::Advise,     -1.0f, { { T::Patient, .15f } }, -0.30f, -0.3f, 0, 0, 0 },
    { on(W::Bump), A::Admire,     -1.0f, { { T::Curious, .15f } }, -0.30f, -0.3f, 0, 0, 0 },
    { on(W::Shot), A::Stare,      -1.0f, { { T::Curious, .15f } }, -0.10f, 0, 0, -0.05f, 3 },
    // ---- shots, a gun in a hand, a gun in a face ----
    { on(W::Shot), A::Flee,        0.40f, { { T::Nervy, .35f }, { T::Bold, -.45f }, { T::Curious, -.10f } }, 0.62f, 0, 0, -0.02f, 0 },
    { on(W::Shot), A::Hide,        0.30f, { { T::Nervy, .10f }, { T::Patient, .15f }, { T::Bold, -.10f } }, 0.55f, 0, 0, 0.03f, 0 },
    { on(W::Shot), A::Duck,        0.42f, { { T::Nervy, .25f }, { T::Hurried, -.10f } }, 0.45f, 0, 0, 0.10f, 0 },
    { on(W::Shot), A::Freeze,      0.02f, { { T::Nervy, .30f }, { T::Bold, -.25f }, { T::Hurried, -.10f }, { T::Patient, .08f } }, 0.75f, 0, 0, 0.08f, 6 },
    { on(W::Shot), A::Warn,       -0.10f, { { T::Bold, .45f }, { T::Kind, .40f }, { T::Sociable, .10f } }, -0.05f, 0, 0, 0, 2 },
    { on(W::Shot), A::CallLaw,     0.10f, { { T::Honest, .35f }, { T::Nervy, .05f }, { T::Bold, .15f } }, 0.10f, 0, 0, -0.10f, 1 },
    { on(W::Shot), A::Film,       -0.28f, { { T::Curious, .45f }, { T::Bold, .40f }, { T::Vain, .20f }, { T::Kind, -.20f } }, -0.45f, 0, 0, -0.06f, 2 },
    { on(W::Shot), A::StepIn,     -1.05f, { { T::Bold, .95f }, { T::Hot, .25f }, { T::Stubborn, .35f }, { T::Kind, .20f } }, -0.90f, 0.40f, 0, 0.22f, 1 },
    { on(W::Shot), A::Investigate,-0.30f, { { T::Curious, .50f }, { T::Bold, .35f } }, -0.60f, 0, 0, -0.10f, 3 },
    { on(W::Shot), A::Shout,      -0.50f, { { T::Hot, .50f }, { T::Bold, .40f }, { T::Stubborn, .20f } }, -0.45f, 0.40f, 0, -0.05f, 1 },
    { on(W::Shot), A::Pray,       -0.45f, { { T::Stubborn, .35f }, { T::Hot, .10f }, { T::Curious, -.10f }, { T::Bold, .25f } }, 0.30f, 0, 0, 0, 1 },
    { on(W::Shot), A::Shield,     -0.10f, { { T::Kind, .40f }, { T::Bold, .25f } }, 0.15f, 0, 0, 0, 0 },
    { on(W::Shot), A::Joke,       -0.60f, { { T::Playful, .55f }, { T::Bold, .25f } }, -0.60f, 0, 0, -0.10f, 1 },
    { on(W::Gun),  A::Avoid,       0.38f, { { T::Nervy, .25f }, { T::Bold, -.20f }, { T::Hurried, .10f } }, 0.30f, 0, -0.10f, 0.06f, 0 },
    { on(W::Gun),  A::Flee,        0.12f, { { T::Nervy, .40f }, { T::Bold, -.45f } }, 0.75f, 0, -0.30f, 0.12f, 0 },
    { on(W::Gun),  A::CallLaw,     0.05f, { { T::Honest, .35f }, { T::Bold, .10f }, { T::Curious, .10f } }, -0.10f, 0, -0.25f, -0.06f, 1 },
    { on(W::Gun),  A::Film,       -0.20f, { { T::Curious, .40f }, { T::Bold, .30f }, { T::Vain, .20f } }, -0.45f, 0, 0, -0.03f, 2 },
    { on(W::Gun),  A::Freeze,     -0.05f, { { T::Nervy, .35f }, { T::Bold, -.20f } }, 0.55f, 0, 0, 0.12f, 4 },
    { on(W::Gun),  A::Scold,      -0.45f, { { T::Bold, .50f }, { T::Stubborn, .35f }, { T::Honest, .15f } }, -0.60f, 0.30f, 0, 0.15f, 1 },
    { on(W::Gun),  A::Joke,       -0.45f, { { T::Playful, .50f }, { T::Bold, .30f } }, -0.60f, 0, 0.10f, 0.06f, 1 },
    { on(W::Gun),  A::Admire,     -0.55f, { { T::Playful, .20f }, { T::Bold, .30f }, { T::Curious, .30f }, { T::Honest, -.15f } }, -0.60f, 0, 0.30f, 0.08f, 1 },
    { on(W::Gun),  A::Stare,       0.18f, { { T::Curious, .20f }, { T::Hurried, -.20f }, { T::Patient, .10f } }, -0.15f, 0, 0, 0, 0 },
    { on(W::Threat), A::HandsUp,   0.70f, { { T::Bold, -.35f }, { T::Stubborn, -.25f }, { T::Patient, .10f } }, 0.30f, -0.2f, 0, 0, 0 },
    { on(W::Threat), A::Flee,      0.22f, { { T::Nervy, .30f }, { T::Hurried, .15f }, { T::Patient, -.20f } }, 0.55f, 0, 0, -0.45f, 0 },
    { on(W::Threat), A::Freeze,    0.25f, { { T::Nervy, .30f }, { T::Bold, -.15f } }, 0.40f, 0, 0, 0, 0 },
    { on(W::Threat), A::Beg,       0.12f, { { T::Sociable, .30f }, { T::Bold, -.30f }, { T::Vain, -.05f }, { T::Nervy, .15f } }, 0.35f, 0, 0, 0.05f, 0 },
    { on(W::Threat), A::Resist,   -0.52f, { { T::Bold, .75f }, { T::Stubborn, .45f }, { T::Hot, .35f } }, -0.60f, 0.50f, 0, 0.05f, 0 },
    { on(W::Threat), A::Advise,   -0.45f, { { T::Patient, .50f }, { T::Kind, .35f }, { T::Bold, .40f }, { T::Nervy, -.15f } }, -0.45f, 0, 0.15f, 0.05f, 0 },
    { on(W::Threat), A::Pray,     -0.35f, { { T::Stubborn, .25f }, { T::Bold, -.05f }, { T::Curious, -.10f } }, 0.40f, 0, 0, 0, 1 },
    // ---- a fight, a quarrel ----
    { on(W::Fist), A::Gather,      0.28f, { { T::Curious, .40f }, { T::Hurried, -.35f }, { T::Nervy, -.15f } }, -0.45f, 0, 0, 0.05f, 6 },
    { on(W::Fist), A::Film,        0.05f, { { T::Curious, .35f }, { T::Vain, .20f }, { T::Kind, -.20f }, { T::Bold, .10f } }, -0.45f, 0, 0, 0, 2 },
    { on(W::Fist), A::StepIn,     -0.45f, { { T::Bold, .65f }, { T::Kind, .30f }, { T::Patient, .15f }, { T::Hurried, -.10f } }, -0.65f, 0.15f, 0, 0.15f, 1 },
    { on(W::Fist), A::Shout,       0.02f, { { T::Hot, .25f }, { T::Honest, .25f }, { T::Bold, .20f }, { T::Sociable, .10f } }, -0.30f, 0.30f, 0, 0, 2 },
    { on(W::Fist), A::CallLaw,     0.02f, { { T::Honest, .35f }, { T::Bold, -.05f }, { T::Curious, .05f } }, 0.10f, 0, -0.15f, -0.05f, 1 },
    { on(W::Fist), A::Avoid,       0.28f, { { T::Nervy, .30f }, { T::Bold, -.25f }, { T::Hurried, .25f } }, 0.45f, 0, 0, 0.03f, 0 },
    { on(W::Fist), A::Applaud,    -0.45f, { { T::Hot, .35f }, { T::Playful, .35f }, { T::Kind, -.35f }, { T::Bold, .10f } }, -0.45f, 0.20f, 0, 0.05f, 2 },
    { on(W::Fist), A::Joke,       -0.35f, { { T::Playful, .55f }, { T::Sociable, .15f } }, -0.45f, 0, 0, 0, 1 },
    { on(W::Fist), A::HoldBack,   -0.25f, { { T::Patient, .35f }, { T::Kind, .25f }, { T::Bold, .20f } }, -0.30f, 0, 0, 0.12f, 1 },
    { on(W::Quarrel), A::Gather,   0.15f, { { T::Curious, .45f }, { T::Hurried, -.35f }, { T::Sociable, .10f } }, -0.30f, 0, 0, 0.12f, 4 },
    { on(W::Quarrel), A::Glance,   0.35f, { { T::Curious, .05f } }, 0, 0, 0, 0.02f, 0 },
    { on(W::Quarrel), A::HoldBack,-0.40f, { { T::Patient, .50f }, { T::Kind, .30f }, { T::Bold, .20f } }, -0.30f, 0, 0, 0.15f, 1 },
    { on(W::Quarrel), A::Joke,    -0.40f, { { T::Playful, .60f } }, -0.30f, 0, 0, 0.05f, 1 },
    { on(W::Quarrel), A::Advise,  -0.35f, { { T::Stubborn, .35f }, { T::Sociable, .25f }, { T::Curious, .15f } }, -0.30f, 0, 0, 0.10f, 1 },
    // ---- somebody is down; two cars have met ----
    { on(W::Down), A::Help,        0.10f, { { T::Kind, .55f }, { T::Bold, .20f }, { T::Hurried, -.25f }, { T::Honest, .10f } }, -0.45f, 0, 0, 0.18f, 2 },
    { on(W::Down), A::CallHelp,    0.10f, { { T::Honest, .20f }, { T::Kind, .30f }, { T::Hurried, -.10f } }, 0.0f, 0, 0, 0.02f, 1 },
    { on(W::Down), A::Gather,      0.25f, { { T::Curious, .40f }, { T::Hurried, -.40f }, { T::Nervy, -.10f } }, -0.45f, 0, 0, 0.10f, 6 },
    { on(W::Down), A::Film,       -0.10f, { { T::Curious, .35f }, { T::Vain, .25f }, { T::Kind, -.40f } }, -0.45f, 0, 0, 0.06f, 2 },
    { on(W::Down), A::Steal,      -0.70f, { { T::Honest, -.85f }, { T::Bold, .25f }, { T::Kind, -.20f } }, -0.45f, 0, 0, 0.12f, 1 },
    { on(W::Down), A::Pray,       -0.40f, { { T::Stubborn, .25f }, { T::Kind, .20f }, { T::Hurried, -.15f } }, 0.0f, 0, 0, 0.06f, 1 },
    { on(W::Down), A::Avoid,       0.10f, { { T::Nervy, .30f }, { T::Hurried, .30f }, { T::Kind, -.30f } }, 0.30f, 0, 0, 0.02f, 0 },
    { on(W::Down), A::Joke,       -0.60f, { { T::Playful, .55f }, { T::Kind, -.25f } }, -0.45f, 0, 0, 0.05f, 1 },
    { on(W::Down), A::Advise,     -0.20f, { { T::Stubborn, .25f }, { T::Curious, .20f }, { T::Sociable, .20f }, { T::Bold, -.05f } }, -0.30f, 0, 0, 0.12f, 1 },
    { on(W::Crash), A::Gather,     0.32f, { { T::Curious, .40f }, { T::Hurried, -.40f } }, -0.45f, 0, 0, 0.08f, 6 },
    { on(W::Crash), A::Film,       0.05f, { { T::Curious, .30f }, { T::Vain, .20f }, { T::Kind, -.15f } }, -0.45f, 0, 0, 0.02f, 2 },
    { on(W::Crash), A::CallHelp,   0.05f, { { T::Kind, .30f }, { T::Honest, .25f } }, 0.0f, 0, 0, 0, 1 },
    { on(W::Crash), A::Help,      -0.15f, { { T::Kind, .45f }, { T::Bold, .35f }, { T::Hurried, -.20f } }, -0.45f, 0, 0, 0.12f, 2 },
    { on(W::Crash), A::Shout,     -0.20f, { { T::Hot, .45f }, { T::Stubborn, .15f }, { T::Bold, .10f } }, -0.30f, 0.30f, 0, 0.05f, 2 },
    { on(W::Crash), A::Advise,    -0.20f, { { T::Stubborn, .30f }, { T::Sociable, .25f }, { T::Curious, .15f } }, -0.30f, 0, 0, 0.08f, 2 },
    { on(W::Crash), A::Joke,      -0.38f, { { T::Playful, .60f } }, -0.45f, 0, 0, 0.03f, 1 },
    { on(W::Crash), A::Stare,      0.22f, { { T::Curious, .15f }, { T::Hurried, -.20f }, { T::Patient, .15f } }, 0.20f, 0, 0, -0.02f, 0 },
    { on(W::Crash), A::Duck,      -0.40f, { { T::Nervy, .45f } }, 0.60f, 0, 0, 0.25f, 0 },
    { on(W::PavementCar), A::Flee, 0.75f, { { T::Nervy, .10f }, { T::Bold, -.10f } }, 0.30f, 0, 0, 0.30f, 0 },
    { on(W::PavementCar), A::Shout,0.10f, { { T::Hot, .45f }, { T::Bold, .30f } }, -0.30f, 0.30f, 0, -0.10f, 3 },
    { on(W::PavementCar), A::Shield,-0.05f,{ { T::Kind, .45f }, { T::Bold, .25f } }, 0.0f, 0, 0, 0.10f, 0 },
    { on(W::PavementCar), A::Freeze,0.0f, { { T::Nervy, .40f }, { T::Bold, -.20f } }, 0.30f, 0, 0, 0.10f, 2 },
    { on(W::PavementCar), A::CallLaw,-0.05f,{ { T::Honest, .40f }, { T::Bold, .05f } }, 0.0f, 0.10f, 0, -0.10f, 1 },
    // ---- the noises of a town ----
    { on(W::Siren), A::Glance,     0.42f, { { T::Curious, .10f } }, 0, 0, 0, 0, 0 },
    { on(W::Siren), A::Stare,      0.02f, { { T::Curious, .40f }, { T::Hurried, -.30f }, { T::Patient, .10f } }, 0.10f, 0, 0, 0.03f, 6 },
    { on(W::Siren), A::Pray,      -0.50f, { { T::Stubborn, .35f }, { T::Kind, .20f }, { T::Nervy, .20f } }, 0.20f, 0, 0, 0, 1 },
    { on(W::Siren), A::Fret,      -0.30f, { { T::Nervy, .60f } }, 0.40f, 0, 0, 0, 2 },
    { on(W::Horn), A::Glance,      0.36f, { { T::Nervy, .15f }, { T::Curious, .10f } }, 0, 0, 0, 0.05f, 0 },
    { on(W::Horn), A::Shout,      -0.45f, { { T::Hot, .60f }, { T::Patient, -.30f } }, 0, 0.45f, 0, 0.10f, 1 },
    { on(W::Music), A::Applaud,    0.10f, { { T::Playful, .30f }, { T::Patient, .25f }, { T::Hurried, -.50f }, { T::Sociable, .10f } }, -0.45f, -0.30f, 0, 0.18f, 8 },
    { on(W::Music), A::Hum,        0.05f, { { T::Playful, .30f }, { T::Vain, .05f } }, -0.30f, -0.30f, 0, 0.05f, 3 },
    { on(W::Music), A::Scold,     -0.55f, { { T::Hot, .35f }, { T::Patient, -.30f }, { T::Playful, -.25f } }, 0, 0.30f, 0, 0.10f, 1 },
    { on(W::Police), A::Glance,    0.36f, { { T::Curious, .15f } }, 0, 0, 0, 0, 0 },
    { on(W::Police), A::Avoid,    -0.15f, { { T::Honest, -.55f }, { T::Nervy, .20f } }, 0.10f, 0, 0, 0.08f, 0 },
    { on(W::Police), A::Stare,     0.0f,  { { T::Curious, .40f }, { T::Hurried, -.30f } }, 0, 0, 0, 0.04f, 4 },
    { on(W::Rain), A::Fret,        0.10f, { { T::Vain, .35f }, { T::Nervy, .10f }, { T::Playful, -.20f } }, 0, 0, 0, 0, 2 },
    { on(W::Rain), A::Hum,        -0.25f, { { T::Playful, .45f }, { T::Patient, .20f } }, 0, 0, 0, 0, 1 },
    // ---- somebody has dropped the shopping; somebody has stolen; somebody has been brave ----
    { on(W::Spill), A::PickUp,     0.15f, { { T::Kind, .55f }, { T::Hurried, -.30f }, { T::Honest, .10f } }, -0.30f, 0, 0, 0.20f, 2 },
    { on(W::Spill), A::Steal,     -0.65f, { { T::Honest, -.75f }, { T::Bold, .15f } }, -0.30f, 0, 0, 0.12f, 1 },
    { on(W::Spill), A::Joke,      -0.30f, { { T::Playful, .55f }, { T::Kind, -.10f } }, -0.30f, 0, 0, 0.06f, 1 },
    { on(W::Spill), A::Glance,     0.34f, {}, 0, 0, 0, 0.03f, 0 },
    { on(W::Theft), A::Shout,      0.25f, { { T::Honest, .40f }, { T::Bold, .30f }, { T::Hot, .15f } }, -0.20f, 0.20f, 0, 0.05f, 3 },
    { on(W::Theft), A::CallLaw,    0.20f, { { T::Honest, .40f } }, 0, 0, 0, 0, 1 },
    { on(W::Theft), A::Fret,       0.05f, { { T::Nervy, .40f } }, 0.20f, 0, 0, 0.05f, 3 },
    { on(W::Theft), A::Stare,      0.20f, { { T::Curious, .25f }, { T::Hurried, -.20f } }, 0, 0, 0, 0.05f, 0 },
    { on(W::Heroics), A::Applaud,  0.45f, { { T::Sociable, .30f }, { T::Kind, .20f }, { T::Playful, .15f } }, -0.30f, 0, 0, 0.05f, 6 },
    { on(W::Heroics), A::Joke,    -0.30f, { { T::Playful, .55f } }, -0.30f, 0, 0, 0.05f, 1 },
    // ---- he has done something to them ----
    { on(W::Bump), A::Scold,       0.20f, { { T::Hot, .55f }, { T::Bold, .20f }, { T::Patient, -.35f }, { T::Kind, -.10f } }, -0.45f, 0.40f, -0.15f, 0, 0 },
    { on(W::Bump), A::Forgive,     0.25f, { { T::Kind, .35f }, { T::Patient, .35f }, { T::Hot, -.35f } }, -0.10f, -0.30f, 0.20f, 0, 0 },
    { on(W::Bump), A::Glance,      0.28f, { { T::Hurried, .30f }, { T::Sociable, -.25f } }, 0, 0, 0, 0, 0 },
    { on(W::Bump), A::Avoid,       0.05f, { { T::Nervy, .40f }, { T::Bold, -.30f } }, 0.60f, 0, -0.30f, 0, 0 },
    { on(W::Bump), A::Joke,       -0.15f, { { T::Playful, .60f }, { T::Hurried, -.10f } }, -0.45f, -0.30f, 0.10f, 0, 0 },
    { on(W::Bump), A::Fret,       -0.25f, { { T::Vain, .55f }, { T::Nervy, .20f } }, 0, 0.10f, 0, 0, 0 },
    { on(W::Bump), A::Resist,     -0.80f, { { T::Hot, .60f }, { T::Bold, .45f }, { T::Patient, -.15f } }, -0.45f, 0.60f, -0.10f, 0, 0 },
    { on(W::Rush), A::Glance,      0.36f, { { T::Curious, .10f } }, 0, 0, 0, 0.05f, 0 },
    { on(W::Rush), A::Shout,      -0.40f, { { T::Hot, .40f }, { T::Stubborn, .15f }, { T::Patient, -.20f } }, 0, 0.30f, -0.10f, 0.10f, 1 },
    { on(W::Rush), A::Joke,       -0.30f, { { T::Playful, .55f }, { T::Sociable, .10f } }, 0, 0, 0.10f, 0.05f, 1 },
    { on(W::Stare), A::Ask,        0.05f, { { T::Sociable, .45f }, { T::Bold, .20f }, { T::Nervy, -.10f } }, -0.30f, 0, 0.10f, 0, 0 },
    { on(W::Stare), A::Avoid,      0.25f, { { T::Nervy, .30f }, { T::Sociable, -.35f }, { T::Bold, -.15f } }, 0.30f, 0, -0.20f, 0, 0 },
    { on(W::Stare), A::Scold,     -0.15f, { { T::Hot, .55f }, { T::Bold, .15f }, { T::Kind, -.15f } }, -0.30f, 0.40f, -0.15f, 0, 0 },
    { on(W::Stare), A::Admire,    -0.30f, { { T::Vain, .60f }, { T::Sociable, .25f } }, -0.30f, 0, 0.10f, 0, 0 },
    { on(W::Block), A::Scold,      0.25f, { { T::Hurried, .40f }, { T::Hot, .30f }, { T::Patient, -.30f } }, -0.30f, 0.30f, 0, 0, 0 },
    { on(W::Block), A::Forgive,    0.28f, { { T::Patient, .30f }, { T::Kind, .20f } }, 0, -0.30f, 0.10f, 0, 0 },
    { on(W::Block), A::Joke,      -0.20f, { { T::Playful, .55f } }, 0, -0.20f, 0.10f, 0, 0 },
    { on(W::Famous), A::Admire,    0.10f, { { T::Curious, .30f }, { T::Sociable, .30f }, { T::Vain, .20f }, { T::Nervy, -.15f }, { T::Hurried, -.20f } }, -0.45f, 0, 0.35f, 0.08f, 3 },
    { on(W::Famous), A::Film,      0.0f,  { { T::Curious, .30f }, { T::Vain, .25f }, { T::Sociable, -.05f } }, -0.45f, 0, 0.05f, 0.02f, 2 },
    { on(W::Famous), A::Stare,     0.25f, { { T::Curious, .20f }, { T::Sociable, -.20f } }, 0, 0, 0, 0, 4 },
    { on(W::Helped, W::Paid), A::Thank, 0.75f, { { T::Kind, .20f }, { T::Sociable, .15f }, { T::Hurried, -.10f } }, -0.10f, -0.20f, 0.10f, 0, 0 },
    { on(W::Helped, W::Paid), A::Joke, -0.05f, { { T::Playful, .50f } }, 0, 0, 0.10f, 0, 0 },
    { on(W::Greeted), A::Greet,    0.55f, { { T::Sociable, .30f }, { T::Kind, .15f }, { T::Hurried, -.10f } }, -0.30f, -0.45f, 0.30f, 0.05f, 0 },
    { on(W::Greeted), A::Glance,   0.30f, { { T::Hurried, .20f } }, 0, 0, 0, 0, 0 },
    { on(W::Greeted), A::Snub,    -0.15f, { { T::Vain, .20f }, { T::Hot, .25f }, { T::Kind, -.30f }, { T::Stubborn, .10f } }, 0, 0.40f, -0.45f, 0, 0 },
    { on(W::Insulted), A::Scold,   0.35f, { { T::Hot, .40f }, { T::Bold, .30f } }, -0.45f, 0.30f, 0, 0, 0 },
    { on(W::Insulted), A::Avoid,   0.25f, { { T::Nervy, .25f }, { T::Patient, .20f }, { T::Bold, -.20f } }, 0.30f, 0, 0, 0, 0 },
    { on(W::Insulted), A::Resist, -0.55f, { { T::Hot, .65f }, { T::Bold, .45f } }, -0.45f, 0.60f, 0, 0, 0 },
    };
    return o;
}

// What somebody does because it is them, over and above what their traits come to.
struct Own { PsyKind who; uint32_t when; A act; float more; const char* why; };
using K = PsyKind;
const Own kOwn[] = {
    { K::Samaritan, kHurt, A::Help, .30f, "cannot walk past" },                    { K::Samaritan, on(W::Shot), A::Shield, .25f, "thinks of the others first" },     { K::Samaritan, on(W::Shot), A::Warn, .30f, "thinks of the others first" },
    { K::Hero, on(W::Shot, W::Fist), A::StepIn, .55f, "somebody has to" },         { K::Hero, on(W::Threat), A::Resist, .30f, "will not be ordered about" },           { K::Hero, kHurt, A::Help, .15f, "somebody has to" },
    { K::Coward, kGuns | on(W::Fist), A::Flee, .35f, "has always run" },           { K::Coward, on(W::Threat), A::Beg, .45f, "would say anything" },                   { K::Coward, kHurt | on(W::Fist), A::Avoid, .20f, "wants no part of it" },
    { K::Filmer, kGuns | kHurt | on(W::Fist, W::Famous), A::Film, .38f, "has the telephone out anyway" },
    { K::Gossip, kHurt | on(W::Fist, W::Quarrel), A::Gather, .30f, "has to know" }, { K::Gossip, on(W::Shot), A::Hide, .25f, "wants to be safe and still see it" },
    { K::Grump, on(W::Bump, W::Block, W::Stare, W::Gun), A::Scold, .28f, "is not having it" }, { K::Grump, kHurt | on(W::PavementCar, W::Horn, W::Rush), A::Shout, .30f, "has been waiting to say that" }, { K::Grump, on(W::Music), A::Scold, .45f, "liked it quieter" },
    { K::Charmer, on(W::Bump), A::Forgive, .30f, "never misses an opening" },      { K::Charmer, on(W::Threat), A::Advise, .40f, "has talked his way out of worse" },  { K::Charmer, on(W::Shot), A::Shield, .3f, "is gallant to the last" },
    { K::Thief, on(W::Down, W::Spill), A::Steal, .45f, "sees an open bag" },       { K::Thief, on(W::Gun), A::Admire, .45f, "knows what it is worth" },                { K::Thief, on(W::Shot), A::Hide, .22f, "knows where to stand" },     { K::Thief, on(W::Police), A::Avoid, .40f, "has reasons" },
    { K::Busybody, kGuns | on(W::Fist, W::PavementCar, W::Theft), A::CallLaw, .32f, "knows the number by heart" }, { K::Busybody, kHurt, A::Advise, .35f, "knows how it is done" }, { K::Busybody, on(W::Gun), A::Scold, .30f, "somebody has to say it" }, { K::Busybody, on(W::Bump), A::Scold, .15f, "somebody has to say it" },
    { K::Dreamer, on(W::Shot, W::Gun, W::PavementCar), A::Freeze, .48f, "has not quite arrived in the present" }, { K::Dreamer, on(W::Bump), A::Forgive, .20f, "was not looking either" },
    { K::Rusher, kHurt | on(W::Fist, W::Gun), A::Avoid, .30f, "has no time for this" }, { K::Rusher, on(W::Bump, W::Block), A::Scold, .20f, "has no time for this" },
    { K::Peacemaker, on(W::Fist), A::StepIn, .45f, "cannot bear it" },             { K::Peacemaker, on(W::Fist, W::Quarrel), A::HoldBack, .45f, "cannot bear it" },    { K::Peacemaker, on(W::Threat), A::Advise, .55f, "believes one can always talk" }, { K::Peacemaker, on(W::Shot), A::StepIn, .35f, "believes one can always talk" },
    { K::Brawler, on(W::Fist), A::Applaud, .45f, "loves it" },                     { K::Brawler, on(W::Bump, W::Threat, W::Insulted), A::Resist, .42f, "has been waiting for it" }, { K::Brawler, on(W::PavementCar, W::Crash, W::Theft), A::Shout, .25f, "wants somebody to shout back" }, { K::Brawler, on(W::Shot), A::Investigate, .45f, "goes where the noise is" },
    { K::Joker, W0, A::Joke, .42f, "cannot help it" },
    { K::Philosopher, on(W::Shot), A::Freeze, .50f, "is thinking about it" },      { K::Philosopher, kHurt, A::Stare, .35f, "is thinking about it" },                  { K::Philosopher, on(W::Down), A::Gather, .15f, "is thinking about it" }, { K::Philosopher, on(W::Threat), A::HandsUp, .25f, "sees no reason to hurry" },
    { K::Peacock, on(W::Bump), A::Fret, .35f, "looks at the sleeve first" },       { K::Peacock, on(W::Stare), A::Admire, .40f, "finds that only natural" },           { K::Peacock, on(W::Rain), A::Fret, .40f, "had the hair done" },
    { K::MotherHen, on(W::Shot, W::PavementCar), A::Warn, .40f, "counts heads" },  { K::MotherHen, kHurt, A::Help, .22f, "has a plaster" },                            { K::MotherHen, on(W::Gun), A::Scold, .30f, "would say it to her own son" },
    { K::Sceptic, on(W::Shot), A::Investigate, .60f, "does not believe it" },      { K::Sceptic, on(W::Gun), A::Stare, .30f, "thinks it is a toy" },                   { K::Sceptic, kHurt, A::Stare, .22f, "thinks it is a trick" },
    { K::WideEyed, kHurt | on(W::Fist, W::Quarrel), A::Gather, .22f, "has never seen that" }, { K::WideEyed, on(W::Siren, W::Police), A::Stare, .35f, "has never seen that" }, { K::WideEyed, on(W::Gun), A::Stare, .22f, "thinks it belongs to the place" },
    { K::OldSoldier, on(W::Shot), A::Hide, .35f, "knows what cover is" },          { K::OldSoldier, on(W::Threat), A::Resist, .35f, "has looked down one of those before" }, { K::OldSoldier, on(W::Gun), A::Scold, .45f, "cannot see it held like that" },
    { K::Shy, on(W::Shot, W::Threat), A::Freeze, .30f, "would like not to be there" }, { K::Shy, on(W::Stare, W::Famous), A::Avoid, .25f, "would like not to be there" }, { K::Shy, on(W::Bump), A::Forgive, .22f, "always thinks it was them" },
    { K::Romantic, on(W::Music), A::Applaud, .30f, "loves that one" },             { K::Romantic, on(W::Shot), A::Shield, .30f, "is gallant to the last" },
    { K::Hypochondriac, kHurt, A::Avoid, .30f, "might catch it" },                 { K::Hypochondriac, on(W::Siren), A::Fret, .50f, "takes it personally" },           { K::Hypochondriac, on(W::Bump), A::Fret, .35f, "counts the bones" }, { K::Hypochondriac, on(W::Shot), A::Duck, .30f, "is sure to be hit" },
    { K::Hustler, on(W::Gun), A::Admire, .42f, "smells a sale" },                  { K::Hustler, on(W::Crash), A::Advise, .30f, "smells a sale" },                     { K::Hustler, on(W::Threat), A::Beg, .30f, "believes in a price" },
    { K::Patriot, on(W::PavementCar, W::Shot, W::Fist, W::Theft), A::Shout, .30f, "not in this city" }, { K::Patriot, on(W::Threat), A::Resist, .30f, "not in this city" }, { K::Patriot, on(W::Gun), A::Scold, .32f, "not in this city" }, { K::Patriot, on(W::Shot), A::CallLaw, .25f, "not in this city" },
    { K::Preacher, kGuns | on(W::Siren, W::Down), A::Pray, .70f, "believes in it" }, { K::Superstitious, kGuns | on(W::Siren, W::Down), A::Pray, .42f, "it helps, usually" }, { K::Superstitious, kHurt, A::Avoid, .15f, "it might rub off" },
    { K::Sleuth, on(W::Shot), A::Hide, .25f, "wants to see and not be seen" },     { K::Sleuth, on(W::Shot, W::Theft, W::Gun), A::CallLaw, .22f, "has all the details" },   { K::Sleuth, kHurt, A::Gather, .22f, "sees more than the others" },
    { K::AnimalLover, on(W::PavementCar, W::Horn), A::Shout, .25f, "thinks of the birds" }, { K::AnimalLover, on(W::Shot), A::Shield, .2f, "takes the dog" },
    { K::Healer, kHurt, A::Help, .45f, "it is their trade" },                      { K::Healer, kHurt, A::CallHelp, .15f, "it is their trade" },                       { K::Healer, on(W::Shot), A::Duck, .20f, "will be needed in a minute" },
    { K::Weary, kHurt | on(W::Fist, W::Siren), A::Stare, .25f, "is too tired to go nearer" }, { K::Weary, on(W::Shot), A::Duck, .35f, "is too tired to run" },
    { K::Miser, on(W::Bump), A::Fret, .40f, "feels for the wallet" },              { K::Miser, on(W::Theft), A::Fret, .40f, "feels for the wallet" },                  { K::Miser, on(W::Threat), A::Resist, .30f, "would rather be shot than robbed" },
    { K::Generous, kHurt, A::Help, .22f, "gives what there is" },                  { K::Lonely, kHurt, A::Gather, .22f, "is glad of the company" },                   { K::Lonely, on(W::Stare), A::Ask, .40f, "is glad of the company" }, { K::Lonely, on(W::Bump), A::Forgive, .20f, "is glad of the company" },
    { K::StarGazer, on(W::Famous), A::Admire, .45f, "has dreamt of this" },        { K::StarGazer, kHurt, A::Film, .15f, "it might be somebody" },
    { K::Prankster, on(W::Fist, W::Crash, W::Bump, W::Rush, W::Down), A::Joke, .40f, "cannot help it" }, { K::Prankster, on(W::Gun), A::Admire, .55f, "thinks it is great" }, { K::Prankster, on(W::Shot), A::Investigate, .45f, "thinks it is great" },
    { K::TimidChild, kGuns, A::Freeze, .30f, "does not understand it" },           { K::Poet, on(W::Shot), A::Hide, .40f, "has thirty lines unfinished" },         { K::Poet, on(W::Gun, W::PavementCar), A::Freeze, .60f, "is looking for the word" }, { K::Poet, on(W::Threat), A::Advise, .75f, "has only words" }, { K::Poet, kHurt, A::Stare, .25f, "is looking for the word" }, { K::Poet, on(W::Fist), A::Avoid, .40f, "cannot look at it" },
    { K::Tidy, on(W::Spill), A::PickUp, .40f, "cannot leave it lying" },           { K::NightBird, on(W::Shot), A::Hide, .25f, "has heard that sound before, at three" }, { K::NightBird, on(W::Fist), A::Joke, .30f, "has seen better ones" },
    // Those who would else be each other's double.
    { K::Lonely, on(W::Down), A::Comfort, 1.60f, "knows what it is to lie there alone" }, { K::Lonely, on(W::Fist), A::Avoid, .45f, "has heard enough shouting" }, { K::Lonely, on(W::Bump), A::Ask, 1.95f, "any talk is a talk" }, { K::Lonely, on(W::Shot), A::Freeze, .55f, "has nobody to run to" },
    { K::WideEyed, on(W::Shot), A::Stare, 1.60f, "takes it for a film" }, { K::WideEyed, on(W::Crash), A::Film, .55f, "wants to show them at home" }, { K::WideEyed, on(W::Bump), A::Ask, 1.95f, "thinks that is how one says hello here" },
    { K::StarGazer, on(W::Gun), A::Film, .75f, "takes it for a scene" }, { K::StarGazer, on(W::Shot), A::Investigate, .65f, "looks for the cameras" }, { K::StarGazer, on(W::Bump), A::Admire, 1.60f, "has seen that face before" },
    { K::Hypochondriac, on(W::Shot), A::Duck, .60f, "must not run, says the doctor" }, { K::Hypochondriac, on(W::Threat), A::Beg, .60f, "mentions the heart" }, { K::Hypochondriac, on(W::Down), A::Advise, .80f, "knows every illness by name" },
    { K::NightBird, on(W::Crash), A::Joke, .55f, "has seen better ones" }, { K::NightBird, on(W::Gun), A::Avoid, .60f, "knows when it is time to go home" }, { K::NightBird, on(W::Down), A::CallHelp, .40f, "knows the number by heart" },
    { K::Philosopher, on(W::Threat), A::Advise, .70f, "has a question first" }, { K::Philosopher, on(W::Fist), A::Advise, 1.60f, "has a question first" }, { K::Philosopher, on(W::Bump), A::Advise, 1.95f, "sees something in it" },
    { K::Dreamer, on(W::Down), A::Freeze, 1.60f, "thought it was a dream" }, { K::Dreamer, on(W::Crash), A::Freeze, 1.60f, "has not quite arrived in the present" },
    { K::Gossip, on(W::Bump), A::Ask, 1.95f, "will have the whole story" }, { K::Charmer, on(W::Down), A::Comfort, 1.60f, "never misses an opening" }, { K::Romantic, on(W::Down), A::Comfort, 1.60f, "holds the hand" },
    { K::Sleuth, on(W::Bump), A::Ask, 1.95f, "wants to know why" }, { K::Superstitious, on(W::Crash), A::Pray, 1.60f, "it was number thirteen" },
};

const char* trait(T t, bool much) {
    static const char* const a[] = { "is bold", "is kind", "is curious", "is in a hurry", "likes company", "is honest", "has a temper", "is vain", "is nervous", "has time", "likes a joke", "does not give way" };
    static const char* const b[] = { "is not bold", "does not care much", "is not curious", "is in no hurry", "keeps to themselves", "is not too honest", "is calm", "does not mind how it looks", "has good nerves", "has no patience", "is serious", "gives way easily" };
    return (much ? a : b)[(int)t];
}
// What cannot be done sitting, or without leaving one's place.
bool leaves(A a) {
    switch (a) { case A::Gather: case A::Flee: case A::Hide: case A::Help: case A::StepIn: case A::Steal: case A::HoldBack: case A::Investigate: case A::PickUp: case A::Comfort: return true; default: return false; }
}
} // namespace

const char* psyActName(PsyAct a) {
    static const char* const n[] = { "nothing", "looks round", "stands and stares", "goes to look", "films it", "rings the police", "rings for an ambulance", "helps", "comforts somebody", "steps in", "shouts", "warns the others",
        "runs", "runs for a door", "ducks", "cannot move", "has the hands up", "helps himself", "makes a joke", "prays", "claps", "gives advice", "scolds", "lets it go", "says thank you", "greets", "keeps away",
        "admires", "begs", "asks", "passes it on", "shields somebody", "holds somebody back", "goes to see what it was", "stands up to him", "gives it back",
        "looks at the time", "looks up at the houses", "yawns", "stretches", "waves to somebody", "picks something up", "hums", "talks to a pigeon", "rehearses something", "looks at themselves in a window", "worries", "looks the other way", "is at something" };
    return a < PsyAct::Count ? n[(int)a] : "?";
}
const char* psyWhatName(PsyWhat w) {
    static const char* const n[] = { "a shove", "somebody who stares", "somebody who runs", "somebody in the way", "a gun in a hand", "rain", "a known face", "a shot", "a fight", "a crash", "a siren", "a horn", "a car on the pavement",
        "somebody on the ground", "music", "the police", "a good turn", "money", "a gun in the face", "a quarrel", "somebody's shopping on the ground", "a theft", "somebody brave", "a hello", "an insult" };
    return w < PsyWhat::Count ? n[(int)w] : "?";
}

bool Psyche::can(const PsySelf& s, PsyAct a, const PsyNotice& n, const PsyScene* e, const char*& no) const {
    no = "";
    if (s.child && (a == A::StepIn || a == A::CallLaw || a == A::Steal || a == A::Scold || a == A::HoldBack || a == A::Pray || a == A::Shield || a == A::Resist)) { no = "is a child"; return false; }
    if (s.child && s.age < 9 && (a == A::CallHelp || a == A::Film || a == A::Help)) { no = "is too small"; return false; }
    if (a == A::Shield) {
        const auto m = m_all.find(s.mate);
        if (m == m_all.end() || !m->second.there || !(m->second.child || (PsyTie)s.tie == PsyTie::Couple || (PsyTie)s.tie == PsyTie::Married)) { no = "has nobody to shield"; return false; }
    }
    if (a == A::Comfort && (!n.who || n.who == s.key || !m_all.count(n.who))) { no = "there is nobody to comfort"; return false; }
    if ((a == A::Help || a == A::Steal || a == A::PickUp || a == A::CallHelp) && n.who == s.key) { no = "is the one it happened to"; return false; }
    if (a == A::Steal && m_f.stars == 0 && e && e->watchers > 9) { no = "too many are looking"; return false; }
    if (leaves(a) && a != A::Flee && a != A::Hide && s.body.works && n.away > 9.0f) { no = "cannot leave their work"; return false; }
    if (e && s.act != a) {
        for (const Option& o : options()) if (o.act == a && (o.when & on(n.what)) && o.most > 0 && e->parts[(int)a] >= o.most) { no = "somebody does that already"; return false; }
        if ((a == A::CallLaw || a == A::CallHelp) && e->had[(int)a] >= 2) { no = "somebody has done that already"; return false; }
        if (a == A::Joke && e->had[(int)a] >= 2) { no = "that one has been made"; return false; }
    }
    return true;
}

void Psyche::weigh(PsySelf& s, const PsyNotice& n) {
    const PsyScene* e = scene(n.event);
    for (PsyChoice& c : s.choice) c = PsyChoice();
    const float crowd = e ? saturate((float)e->watchers / 8.0f) : 0.0f, late = s.need[(int)PsyNeed::Time];
    for (const Option& o : options()) {
        if (!(o.when & on(n.what))) continue;
        const char* no;
        if (!can(s, o.act, n, e, no)) continue;
        PsyChoice c; c.act = o.act; c.score = o.base;
        auto add = [&](float v, const char* why, float worth = 1.0f) {                 // worth: how good a reason it is to give
            c.score += v;
            const float says = *why ? v * worth : 0.0f;
            for (PsyReason& r : c.top) if (says > r.weight) { PsyReason was = r; r = { why, says }; for (PsyReason* k = &r + 1; k < c.top + 3; ++k) std::swap(*k, was); break; }
        };
        for (const Pull& p : o.pulls) { const float t = 2.0f * s.trait(p.t) - 1.0f; add(p.w * t, trait(p.t, t > 0.0f), t > 0.0f ? 1.0f : 0.5f); }
        add(o.fear * s.fear, o.fear > 0.0f ? "is frightened" : "is not frightened");
        add(o.anger * s.anger, "is angry");
        if (n.player || n.what <= W::Block) add(o.regard * s.regard, s.regard * o.regard > 0.0f ? (s.regard > 0.0f ? "thinks well of him" : "thinks badly of him") : "");
        add(-o.far_ * n.away * 0.1f, o.far_ < 0.0f ? "is far enough away" : "");
        if (leaves(o.act) && o.act != A::Flee && o.act != A::Hide) {
            add(-0.45f * late, "");
            add(-0.35f * s.need[(int)PsyNeed::Rest] * (s.body.sits ? 1.5f : 0.6f), "");
        }
        // Where many stand, each waits for another to do it. The born helpers do not count heads.
        if (o.act == A::Help || o.act == A::CallHelp || o.act == A::CallLaw || o.act == A::StepIn)
            add(-0.35f * crowd * (1.2f - s.trait(T::Kind)), "") , add(crowd < 0.15f ? 0.12f : 0.0f, "nobody else is there to do it");
        if (o.act == A::Gather) add(0.18f * crowd * (1.0f - s.trait(T::Stubborn)), "others are looking too");
        if (o.act == A::Flee && n.sure < 0.5f) add(-0.25f * (1.0f - n.sure), "");
        if (o.act == A::Investigate) add(0.5f * (0.7f - n.sure), "does not know what it was");
        if (o.act == A::Steal) { add(m_f.stars > 0 || (e && e->player) ? 0.1f : 0.0f, "everybody looks elsewhere"); add(s.need[(int)PsyNeed::Food] * 0.1f, "is hungry"); }
        if (o.act == A::Film) add(s.age > 65 ? -0.3f : 0.0f, "");
        for (const Own& k : kOwn) if (k.who == s.kind && k.act == o.act && (k.when & on(n.what))) add(k.more, k.why, 1.5f);
        if (o.act == s.act && s.act != A::None) add(0.08f, "has begun with it", 0.3f);                 // nobody turns on their heel for nothing
        add(0.20f * (s.roll() - 0.5f), "just so", 0.4f);
        // Into the best three.
        for (int i = 0; i < 3; ++i) if (c.score > s.choice[i].score || s.choice[i].act == A::None) { std::swap(c, s.choice[i]); if (c.act == A::None) break; }
    }
    const float want = 0.26f + 0.16f * late * (n.what == W::Siren || n.what == W::Horn || n.what == W::Music || n.what == W::Quarrel ? 1.0f : 0.0f);
    if (s.choice[0].score < (n.what == W::Shot || n.what == W::Threat || n.what == W::PavementCar ? -1.0f : want)) s.choice[0].act = A::None;
}

} // namespace pm
