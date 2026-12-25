// DriversKinds.cpp - the kinds of driver, one paragraph each, and who takes which car
// out at what hour. What the numbers mean is in Drivers.h.
#include "Drivers.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

float unit(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return (float)(h >> 8) / 16777216.0f;
}

DriverWays kind(const char* name, float often, float from, float to) {
    DriverWays w{};
    w.name = name; w.often = often; w.from = from; w.to = to;
    w.pace = 1.0f; w.spread = 0.06f; w.gap = 1.0f; w.foot = 1.0f; w.pushy = 0.5f; w.lanes = 0.6f; w.reckless = 0.08f;
    w.courtesy = 0.4f; w.thanks = 0.4f; w.gives = 0.4f; w.patience = 7.0f; w.horn = 0.4f; w.temper = 0.4f; w.nerve = 0.5f; w.nosy = 0.3f;
    w.signals = 0.8f; w.papers = 0.5f; w.argues = 0.4f; w.flees = 0.08f; w.habit = "";
    return w;
}

std::vector<DriverWays> table() {
    std::vector<DriverWays> t((size_t)kDriverKinds);
    auto at = [&](DriverKind k) -> DriverWays& { return t[(size_t)k]; };

    // Knows every hole in the road, and which lane moves. Uses the horn as others use a comma.
    DriverWays& cab = at(DriverKind::Cabbie) = kind("a cabbie", 0.0f, 0.0f, 24.0f);
    cab.pace = 1.13f; cab.gap = 0.80f; cab.foot = 1.25f; cab.pushy = 0.85f; cab.lanes = 1.0f; cab.reckless = 0.22f; cab.courtesy = 0.25f; cab.thanks = 0.5f; cab.gives = 0.2f;
    cab.patience = 2.2f; cab.horn = 0.9f; cab.temper = 0.6f; cab.nerve = 0.85f; cab.nosy = 0.15f; cab.parks = 0.55f; cab.signals = 0.35f; cab.argues = 0.85f; cab.papers = 0.7f; cab.flees = 0.02f;
    cab.habit = "changes to whichever lane moves, taps the horn at a green before it is green";

    // Forty parcels, and the city has put a street in front of every door.
    DriverWays& van = at(DriverKind::LateVan) = kind("a delivery driver who is late", 0.05f, 6.5f, 20.0f);
    van.pace = 1.10f; van.gap = 0.86f; van.foot = 1.2f; van.pushy = 0.72f; van.lanes = 0.8f; van.reckless = 0.18f; van.courtesy = 0.15f; van.gives = 0.25f; van.patience = 2.8f;
    van.horn = 0.7f; van.temper = 0.65f; van.nerve = 0.65f; van.nosy = 0.05f; van.parks = 1.0f; van.signals = 0.45f; van.argues = 0.45f; van.papers = 0.2f; van.flees = 0.30f;
    van.habit = "stands in the lane with the flashers on, runs in, runs out";

    // A drive is a drive. The road has been there for a hundred years and will not run away.
    DriverWays& sun = at(DriverKind::Sunday) = kind("a Sunday driver", 0.7f, 9.5f, 19.0f);
    sun.pace = 0.76f; sun.gap = 1.55f; sun.room = 0.8f; sun.foot = 0.62f; sun.late = 0.7f; sun.pushy = 0.08f; sun.lanes = 0.05f; sun.reckless = 0.0f; sun.courtesy = 0.8f; sun.thanks = 0.8f;
    sun.gives = 0.9f; sun.patience = 26.0f; sun.horn = 0.03f; sun.temper = 0.08f; sun.nerve = 0.45f; sun.nosy = 0.8f; sun.miss = 0.06f; sun.dozes = 0.10f; sun.signals = 1.0f; sun.forgets = 0.30f;
    sun.argues = 0.3f; sun.papers = 0.9f; sun.flees = 0.0f;
    sun.habit = "looks at the shop windows, leaves the indicator on for six streets";

    // Mirror, signal, mirror, clutch, and the thing has died again.
    DriverWays& lrn = at(DriverKind::Learner) = kind("a learner", 0.5f, 9.0f, 19.0f);
    lrn.pace = 0.70f; lrn.gap = 1.9f; lrn.room = 1.6f; lrn.foot = 0.48f; lrn.late = 1.0f; lrn.shy = 1.8f; lrn.pushy = 0.0f; lrn.lanes = 0.0f; lrn.reckless = 0.0f; lrn.courtesy = 0.6f; lrn.thanks = 0.9f;
    lrn.gives = 1.0f; lrn.patience = 40.0f; lrn.horn = 0.0f; lrn.temper = 0.02f; lrn.nerve = 0.12f; lrn.nosy = 0.1f; lrn.stall = 0.30f; lrn.miss = 0.05f; lrn.signals = 1.0f; lrn.forgets = 0.12f;
    lrn.argues = 0.15f; lrn.papers = 1.0f; lrn.flees = 0.0f;
    lrn.habit = "stops two metres before the line, stalls at the green, says sorry to the bonnet";

    // The same eleven kilometres twice a day for nine years. Drives it in their sleep, and sometimes does.
    DriverWays& com = at(DriverKind::Commuter) = kind("a commuter", 1.9f, 6.5f, 20.0f);
    com.pace = 1.02f; com.gap = 0.94f; com.pushy = 0.52f; com.lanes = 0.6f; com.courtesy = 0.4f; com.patience = 6.0f; com.horn = 0.4f; com.temper = 0.55f; com.nosy = 0.45f; com.dozes = 0.05f;
    com.signals = 0.7f; com.argues = 0.4f; com.papers = 0.8f;
    com.habit = "knows the lights by heart and rolls off exactly at the green";

    // It has four exhausts, and all of them are for you.
    DriverWays& show = at(DriverKind::ShowOff) = kind("a show-off", 0.35f, 11.0f, 3.0f);
    show.pace = 1.24f; show.gap = 0.78f; show.foot = 1.3f; show.pushy = 0.95f; show.lanes = 0.95f; show.reckless = 0.35f; show.courtesy = 0.12f; show.thanks = 0.1f; show.gives = 0.35f;
    show.patience = 2.0f; show.horn = 0.6f; show.temper = 0.55f; show.nerve = 0.8f; show.nosy = 0.1f; show.signals = 0.2f; show.argues = 0.7f; show.follows = 0.25f; show.papers = 0.15f; show.flees = 0.15f;
    show.habit = "off the light like a cork, slow past any cafe with people in front of it";

    // Where are we? Left, it says. It says left now. That was it.
    DriverWays& tou = at(DriverKind::Tourist) = kind("a tourist who looks for a street", 0.6f, 9.0f, 23.0f);
    tou.pace = 0.80f; tou.gap = 1.4f; tou.room = 0.5f; tou.foot = 0.75f; tou.late = 0.8f; tou.pushy = 0.1f; tou.lanes = 0.15f; tou.reckless = 0.0f; tou.courtesy = 0.6f; tou.thanks = 0.9f; tou.gives = 0.8f;
    tou.patience = 18.0f; tou.horn = 0.04f; tou.temper = 0.15f; tou.nerve = 0.25f; tou.nosy = 0.9f; tou.miss = 0.28f; tou.dozes = 0.08f; tou.signals = 0.8f; tou.forgets = 0.15f; tou.argues = 0.35f;
    tou.papers = 0.9f; tou.flees = 0.0f;
    tou.habit = "crawls past every corner reading the sign, then turns off at the wrong one";

    // Three in the morning, all the lights green, and nobody to tell.
    DriverWays& owl = at(DriverKind::NightOwl) = kind("a night driver", 0.12f, 22.0f, 5.5f);
    owl.pace = 1.12f; owl.gap = 1.1f; owl.pushy = 0.4f; owl.lanes = 0.4f; owl.reckless = 0.15f; owl.courtesy = 0.5f; owl.patience = 9.0f; owl.horn = 0.12f; owl.temper = 0.15f; owl.nerve = 0.7f;
    owl.nosy = 0.4f; owl.signals = 0.4f; owl.argues = 0.3f; owl.papers = 0.4f; owl.flees = 0.12f; owl.late = 0.2f;
    owl.habit = "one hand on the wheel, the window down in any weather";

    // Somebody is singing in the back and somebody is hitting them.
    DriverWays& par = at(DriverKind::Parent) = kind("a parent with children in the back", 0.9f, 7.0f, 20.5f);
    par.pace = 0.90f; par.gap = 1.45f; par.room = 0.4f; par.foot = 0.72f; par.late = 0.35f; par.pushy = 0.2f; par.lanes = 0.25f; par.reckless = 0.0f; par.courtesy = 0.65f; par.thanks = 0.8f; par.gives = 1.0f;
    par.patience = 9.0f; par.horn = 0.2f; par.temper = 0.35f; par.nerve = 0.3f; par.nosy = 0.1f; par.miss = 0.05f; par.dozes = 0.14f; par.parks = 0.10f; par.signals = 0.95f; par.argues = 0.5f;
    par.papers = 1.0f; par.flees = 0.0f;
    par.habit = "misses the green because of what goes on in the back seat";

    // The gentleman in the back has not spilled a drop since 1998.
    DriverWays& cha = at(DriverKind::Chauffeur) = kind("a professional", 0.3f, 6.0f, 1.0f);
    cha.pace = 0.98f; cha.spread = 0.02f; cha.gap = 1.35f; cha.room = 0.3f; cha.foot = 0.80f; cha.pushy = 0.3f; cha.lanes = 0.35f; cha.reckless = 0.0f; cha.courtesy = 0.9f; cha.thanks = 1.0f; cha.gives = 0.95f;
    cha.patience = 24.0f; cha.horn = 0.03f; cha.temper = 0.03f; cha.nerve = 0.95f; cha.nosy = 0.0f; cha.signals = 1.0f; cha.argues = 0.5f; cha.papers = 1.0f; cha.flees = 0.0f; cha.shy = 0.5f;
    cha.habit = "never brakes where lifting a foot will do";

    // Yes. Yes. No, I am driving. No, I can talk.
    DriverWays& pho = at(DriverKind::OnPhone) = kind("somebody on the telephone", 0.6f, 8.0f, 23.0f);
    pho.pace = 0.92f; pho.gap = 1.35f; pho.foot = 0.8f; pho.late = 1.5f; pho.pushy = 0.3f; pho.lanes = 0.15f; pho.reckless = 0.10f; pho.courtesy = 0.2f; pho.thanks = 0.1f; pho.gives = 0.3f; pho.patience = 14.0f;
    pho.horn = 0.15f; pho.temper = 0.3f; pho.nerve = 0.5f; pho.nosy = 0.0f; pho.miss = 0.14f; pho.dozes = 0.45f; pho.signals = 0.15f; pho.forgets = 0.25f; pho.argues = 0.35f; pho.papers = 0.4f; pho.flees = 0.12f;
    pho.habit = "sits through the green, drifts from one side of the lane to the other";

    // There is a car coming. There is another one. There will always be one.
    DriverWays& ner = at(DriverKind::Nervous) = kind("a nervous driver", 0.6f, 9.0f, 19.0f);
    ner.pace = 0.84f; ner.gap = 1.8f; ner.room = 1.2f; ner.foot = 0.6f; ner.late = 0.5f; ner.shy = 0.9f; ner.pushy = 0.0f; ner.lanes = 0.05f; ner.reckless = 0.0f; ner.courtesy = 0.75f; ner.thanks = 0.7f; ner.gives = 1.0f;
    ner.patience = 30.0f; ner.horn = 0.01f; ner.temper = 0.05f; ner.nerve = 0.05f; ner.nosy = 0.2f; ner.stall = 0.04f; ner.miss = 0.05f; ner.signals = 1.0f; ner.argues = 0.1f; ner.papers = 0.7f; ner.flees = 0.05f;
    ner.habit = "keeps two car lengths at a red light, brakes for a paper bag";

    // Fifty years behind a wheel. Has seen that before, and that, and that too.
    DriverWays& old = at(DriverKind::OldHand) = kind("an old hand", 0.9f, 6.0f, 22.0f);
    old.pace = 0.94f; old.gap = 1.25f; old.foot = 0.85f; old.pushy = 0.35f; old.lanes = 0.3f; old.reckless = 0.0f; old.courtesy = 0.75f; old.thanks = 0.9f; old.gives = 0.8f; old.patience = 16.0f; old.horn = 0.1f;
    old.temper = 0.15f; old.nerve = 0.8f; old.nosy = 0.25f; old.signals = 0.9f; old.argues = 0.6f; old.papers = 0.6f; old.flees = 0.0f;
    old.habit = "lifts one finger from the wheel to say thank you";

    // Twelve hours of ward six. Home is that way. Probably.
    DriverWays& wea = at(DriverKind::Weary) = kind("somebody on the way home from a night shift", 0.5f, 5.0f, 10.0f);
    wea.pace = 0.90f; wea.gap = 1.3f; wea.foot = 0.7f; wea.late = 0.9f; wea.pushy = 0.2f; wea.lanes = 0.15f; wea.courtesy = 0.5f; wea.gives = 0.7f; wea.patience = 15.0f; wea.horn = 0.08f; wea.temper = 0.25f;
    wea.nerve = 0.7f; wea.nosy = 0.0f; wea.stall = 0.03f; wea.miss = 0.08f; wea.dozes = 0.35f; wea.signals = 0.6f; wea.argues = 0.2f; wea.papers = 0.6f; wea.flees = 0.04f;
    wea.habit = "shuts the eyes at a red light, for a moment only";

    // Two ladders, a boiler, and a man who does not know the word schedule.
    DriverWays& trd = at(DriverKind::Tradesman) = kind("a tradesman with a full load", 0.5f, 6.0f, 18.5f);
    trd.pace = 0.98f; trd.gap = 1.15f; trd.foot = 0.72f; trd.pushy = 0.55f; trd.lanes = 0.45f; trd.reckless = 0.08f; trd.courtesy = 0.45f; trd.thanks = 0.7f; trd.gives = 0.45f; trd.patience = 5.0f; trd.horn = 0.5f;
    trd.temper = 0.45f; trd.nerve = 0.8f; trd.nosy = 0.4f; trd.parks = 0.45f; trd.signals = 0.55f; trd.argues = 0.8f; trd.papers = 0.35f; trd.flees = 0.06f;
    trd.habit = "takes the corners as if the ladders were his own, whistles at the lights";

    // Time is money, and you are standing on it.
    DriverWays& sal = at(DriverKind::Salesman) = kind("a salesman between two appointments", 0.7f, 8.0f, 20.0f);
    sal.pace = 1.17f; sal.gap = 0.78f; sal.foot = 1.2f; sal.pushy = 0.9f; sal.lanes = 0.9f; sal.reckless = 0.2f; sal.courtesy = 0.05f; sal.thanks = 0.15f; sal.gives = 0.1f; sal.patience = 2.0f; sal.horn = 0.85f;
    sal.temper = 0.75f; sal.nerve = 0.5f; sal.nosy = 0.05f; sal.signals = 0.3f; sal.argues = 0.75f; sal.papers = 0.95f; sal.flees = 0.03f;
    sal.habit = "flashes the lights at whoever is in front, whoever that is";

    // It is his mother's. She does not know it is out.
    DriverWays& stu = at(DriverKind::Student) = kind("a student in a borrowed car", 0.6f, 11.0f, 3.0f);
    stu.pace = 1.04f; stu.gap = 1.0f; stu.foot = 0.9f; stu.pushy = 0.45f; stu.lanes = 0.5f; stu.reckless = 0.12f; stu.courtesy = 0.55f; stu.thanks = 0.6f; stu.gives = 0.5f; stu.patience = 9.0f; stu.horn = 0.2f;
    stu.temper = 0.2f; stu.nerve = 0.4f; stu.nosy = 0.5f; stu.stall = 0.09f; stu.miss = 0.10f; stu.dozes = 0.10f; stu.signals = 0.5f; stu.forgets = 0.1f; stu.argues = 0.3f; stu.papers = 0.15f; stu.flees = 0.35f;
    stu.habit = "stalls once, laughs, and hopes nobody he knows has seen the car";

    // The bass is in the third lane, and the car is in the second.
    DriverWays& mus = at(DriverKind::Music) = kind("somebody who sings at the wheel", 0.5f, 10.0f, 3.0f);
    mus.pace = 0.99f; mus.gap = 1.05f; mus.late = 0.3f; mus.pushy = 0.35f; mus.lanes = 0.35f; mus.courtesy = 0.85f; mus.thanks = 0.9f; mus.gives = 0.7f; mus.patience = 22.0f; mus.horn = 0.15f; mus.temper = 0.0f;
    mus.nerve = 0.6f; mus.nosy = 0.2f; mus.miss = 0.05f; mus.dozes = 0.16f; mus.signals = 0.5f; mus.argues = 0.2f; mus.papers = 0.3f; mus.flees = 0.04f;
    mus.habit = "keeps time on the roof, and weaves a little in the chorus";

    // The limit is a number. It is that number.
    DriverWays& rul = at(DriverKind::RuleKeeper) = kind("a keeper of the rules", 0.5f, 7.0f, 21.0f);
    rul.pace = 0.93f; rul.spread = 0.01f; rul.gap = 1.3f; rul.foot = 0.85f; rul.pushy = 0.15f; rul.lanes = 0.1f; rul.reckless = 0.0f; rul.courtesy = 0.3f; rul.thanks = 0.6f; rul.gives = 1.0f; rul.patience = 6.0f;
    rul.horn = 0.45f; rul.temper = 0.6f; rul.nerve = 0.6f; rul.nosy = 0.3f; rul.shy = 0.3f; rul.signals = 1.0f; rul.argues = 0.95f; rul.papers = 1.0f; rul.flees = 0.0f;
    rul.habit = "drives at the limit in the left lane so that others do too";

    // After you. No, please. No, really.
    DriverWays& kin = at(DriverKind::Kindly) = kind("somebody who lets everybody in", 0.6f, 8.0f, 22.0f);
    kin.pace = 0.93f; kin.gap = 1.35f; kin.room = 0.5f; kin.foot = 0.8f; kin.pushy = 0.1f; kin.lanes = 0.15f; kin.reckless = 0.0f; kin.courtesy = 1.0f; kin.thanks = 1.0f; kin.gives = 1.0f; kin.patience = 30.0f;
    kin.horn = 0.02f; kin.temper = 0.0f; kin.nerve = 0.5f; kin.nosy = 0.4f; kin.signals = 0.9f; kin.argues = 0.5f; kin.papers = 0.3f; kin.flees = 0.0f;
    kin.habit = "waves three cars in, and then a fourth";

    // Two minutes away, says the telephone. It has said so for ten minutes.
    DriverWays& hai = at(DriverKind::HailRide) = kind("a hired car that looks for its passenger", 0.5f, 7.0f, 4.0f);
    hai.pace = 0.95f; hai.gap = 1.1f; hai.pushy = 0.55f; hai.lanes = 0.5f; hai.courtesy = 0.35f; hai.gives = 0.4f; hai.patience = 7.0f; hai.horn = 0.3f; hai.temper = 0.35f; hai.nerve = 0.55f; hai.nosy = 0.05f;
    hai.miss = 0.10f; hai.parks = 0.90f; hai.signals = 0.6f; hai.dozes = 0.08f; hai.argues = 0.4f; hai.papers = 0.7f; hai.flees = 0.04f;
    hai.habit = "slows at every door with somebody in it, stops where it says stop";

    // What happened there? Slower. Was that a foot?
    DriverWays& nos = at(DriverKind::Nosy) = kind("somebody who has to see everything", 0.5f, 9.0f, 22.0f);
    nos.pace = 0.90f; nos.gap = 1.2f; nos.pushy = 0.2f; nos.lanes = 0.2f; nos.courtesy = 0.5f; nos.gives = 0.7f; nos.patience = 12.0f; nos.horn = 0.15f; nos.temper = 0.2f; nos.nerve = 0.45f; nos.nosy = 1.0f;
    nos.miss = 0.08f; nos.dozes = 0.18f; nos.signals = 0.7f; nos.forgets = 0.15f; nos.argues = 0.4f; nos.papers = 0.5f; nos.flees = 0.0f;
    nos.habit = "brakes for a quarrel on the pavement";

    // The heater is on, the seat is soft, and it is only four more blocks.
    DriverWays& slp = at(DriverKind::Sleepy) = kind("a sleepy driver", 0.12f, 22.0f, 8.0f);
    slp.pace = 0.82f; slp.spread = 0.10f; slp.gap = 1.5f; slp.foot = 0.6f; slp.late = 1.2f; slp.pushy = 0.05f; slp.lanes = 0.05f; slp.courtesy = 0.3f; slp.gives = 0.5f; slp.patience = 25.0f; slp.horn = 0.03f; slp.temper = 0.1f;
    slp.nerve = 0.5f; slp.nosy = 0.0f; slp.miss = 0.12f; slp.dozes = 0.50f; slp.signals = 0.3f; slp.forgets = 0.2f; slp.argues = 0.2f; slp.papers = 0.5f; slp.flees = 0.05f;
    slp.habit = "wakes up at the horn behind and is off at once, much too fast";

    // Everybody in this city drives like an idiot, and all of them are in front of him.
    DriverWays& hot = at(DriverKind::Hothead) = kind("a hothead", 0.45f, 0.0f, 24.0f);
    hot.pace = 1.14f; hot.gap = 0.76f; hot.foot = 1.3f; hot.pushy = 1.0f; hot.lanes = 0.9f; hot.reckless = 0.28f; hot.courtesy = 0.0f; hot.thanks = 0.05f; hot.gives = 0.05f; hot.patience = 1.3f; hot.horn = 1.0f;
    hot.temper = 1.0f; hot.nerve = 0.8f; hot.nosy = 0.05f; hot.signals = 0.15f; hot.argues = 1.0f; hot.follows = 0.75f; hot.papers = 0.05f; hot.flees = 0.05f;
    hot.habit = "talks to the windscreen the whole way, with both hands";
    return t;
}

// 1 within their hours, a little outside them.
float about(float h, float a, float b) {
    if (a == 0.0f && b == 24.0f) return 1.0f;
    const bool in = a <= b ? h >= a && h < b : h >= a || h < b;
    return in ? 1.0f : 0.02f;
}
} // namespace

const DriverWays& driverWays(DriverKind k) {
    static const std::vector<DriverWays> all = table();
    return all[(size_t)std::min((int)k, kDriverKinds - 1)];
}

DriverKind driverFor(DriverCarSort car, float hour, float rain, uint32_t seed) {
    using K = DriverKind; using S = DriverCarSort;
    float w[kDriverKinds], all = 0.0f;
    for (int i = 0; i < kDriverKinds; ++i) w[i] = driverWays((K)i).often * about(hour, driverWays((K)i).from, driverWays((K)i).to);
    auto by = [&](K k, float f) { w[(int)k] *= f; };
    auto only = [&](std::initializer_list<std::pair<K, float>> l) { for (float& x : w) x = 0.0f; for (const auto& p : l) w[(int)p.first] = p.second * about(hour, driverWays(p.first).from, driverWays(p.first).to); };
    const bool night = hour >= 22.0f || hour < 5.5f;
    switch (car) {
    // The badge on the roof does not make them all alike: one in three is somebody else inside.
    case S::Cab: only({ { K::Cabbie, 6.0f }, { K::OldHand, 0.8f }, { K::Hothead, 0.6f }, { K::Music, 0.6f }, { K::Weary, 0.5f }, { K::Kindly, 0.3f }, { K::OnPhone, 0.5f } }); break;
    case S::Van: only({ { K::LateVan, 5.0f }, { K::Tradesman, 2.2f }, { K::Music, 0.5f }, { K::Hothead, 0.5f }, { K::OldHand, 0.6f }, { K::OnPhone, 0.4f } }); break;
    case S::Lorry: only({ { K::Tradesman, 3.0f }, { K::OldHand, 2.0f }, { K::LateVan, 1.4f }, { K::Weary, 0.5f }, { K::Kindly, 0.4f } }); break;
    case S::Limousine: only({ { K::Chauffeur, 7.0f }, { K::OldHand, 0.5f }, { K::ShowOff, 0.3f } }); break;
    case S::Pickup: by(K::Tradesman, 6.0f); by(K::Chauffeur, 0.0f); by(K::HailRide, 0.1f); by(K::ShowOff, 0.6f); break;
    case S::Sporty: by(K::ShowOff, 9.0f); by(K::Salesman, 1.8f); by(K::Learner, 0.0f); by(K::Parent, 0.05f); by(K::HailRide, 0.0f); by(K::Tradesman, 0.1f); by(K::Hothead, 1.7f); break;
    case S::Smart: by(K::Salesman, 2.2f); by(K::Chauffeur, 5.0f); by(K::HailRide, 2.2f); by(K::Learner, 0.1f); by(K::Student, 0.4f); by(K::Tradesman, 0.1f); break;
    case S::Family: by(K::Parent, 4.5f); by(K::ShowOff, 0.05f); by(K::Tourist, 1.6f); by(K::Chauffeur, 0.2f); by(K::HailRide, 1.5f); break;
    case S::Small: by(K::Learner, 2.8f); by(K::Student, 2.0f); by(K::Nervous, 1.7f); by(K::ShowOff, 0.3f); by(K::Chauffeur, 0.0f); by(K::Tradesman, 0.2f); break;
    case S::Old: by(K::OldHand, 3.0f); by(K::Sunday, 2.6f); by(K::Student, 1.8f); by(K::Chauffeur, 0.1f); by(K::HailRide, 0.1f); by(K::Salesman, 0.3f); by(K::Learner, 0.3f); break;
    default: by(K::Tradesman, 0.4f); by(K::Chauffeur, 0.6f); break;
    }
    // Who can stay at home when it pours, does; and at night the street belongs to a few.
    if (rain > 0.4f) { by(K::Sunday, 0.3f); by(K::Learner, 0.4f); by(K::Nervous, 1.3f); by(K::ShowOff, 0.6f); }
    if (night) { by(K::NightOwl, 9.0f); by(K::Sleepy, 7.0f); }
    for (float x : w) all += x;
    if (all <= 0.0f) return K::Commuter;
    float u = unit(seed, 1) * all;
    for (int i = 0; i < kDriverKinds; ++i) { if (w[i] <= 0.0f) continue; if (u < w[i]) return (K)i; u -= w[i]; }
    return K::Commuter;
}

const char* driverActName(DriverAct a) {
    static const char* const n[] = { "drives", "lets somebody in", "says thank you", "has stalled", "looks for a street", "stands in the lane", "slows to look", "wakes up", "waves the player over",
        "protests", "creeps up", "goes round", "follows the player", "is shaken", "is out of the car", "hides behind the wheel", "wants away from here" };
    return (int)a >= 0 && a < DriverAct::Count ? n[(int)a] : "?";
}

} // namespace pm
