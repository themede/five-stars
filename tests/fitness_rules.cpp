// =============================================================================
//  fitness_rules.cpp - does a body gain, lose and train the way measured people do?
//
//  "own" = a study the numbers were tuned on, so it only proves that nothing has
//  slipped since; "other" = one the code was not made from. Sources: docs/anatomy/fitness.md.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\fitness_rules.cpp
//        src\game\Fitness.cpp src\game\Person.cpp src\game\Physique.cpp src\anim\BodyPlan.cpp
//        /Fobuild\tobj\ /Fe:build\fitness_rules.exe
//  fitness_rules.exe -line   only the story of one man in numbers
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>
#include "../src/game/Fitness.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-74s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}
static void within(double got, double lo, double hi, const char* what) {
    char line[160];
    std::snprintf(line, sizeof(line), "%s [%.3g .. %.3g]", what, lo, hi);
    check(got >= lo && got <= hi, line, got);
}

static BodySpec spec(float age, float height, float female, float bmi) {
    BodySpec s;
    s.age = age; s.height = height; s.female = female; s.bmi = bmi;
    return s;
}
static FigureShape shape(float muscle, float fat) { FigureShape s; s.setMuscle(muscle); s.fat = fat; return s; }
static double diff(const FitBody& a, const FitBody& b) {
    double d = std::fabs(a.fat - b.fat);
    for (int g = 0; g < kMuscleGroups; ++g) d = std::max(d, std::fabs(a.muscle[g] - b.muscle[g]));
    return d;
}

// ---------------------------------------------------------------------------
static void testScales() {
    std::printf("[the scales of FigureShape against published people]\n");
    within(fatShareOf(.04f, 0), .050, .107, "other: fat of a man on the stage, 5.0 .. 10.7%");
    within(fatShareOf(.04f, 1), .081, .183, "other: of a woman on the stage, 8.1 .. 18.3%");
    // US median BMI is about 29 at 60-79; DXA means 30.9 and 42.4%.
    within(shapeOf(fitFromShape(spec(65, 0, 0, 0), shape(.3f, .9f))).fat, .89, .91, "the picture comes back from the kilograms");
    within(fatShareOf(.9f, 0), .28, .34, "other: man of 60-79, DXA mean 30.9%, is nearly stout (.9)");
    within(fatShareOf(1.f, 1), .38, .46, "other: woman of 60-79, DXA mean 42.4%, is stout (1)");
    const FitBody man40 = fitFromSpec(spec(35, 1.76f, 0, 40));
    within(fatShare(man40), .33, .41, "other: man of index 40, DXA 33.6 .. 37.6% (Physique says)");
    const FitBody fit = fitFromShape(spec(30, 1.79f, 0, 0), FigureShape());
    within(massOf(fit), 72.5, 75, "ordinary man of 1.79: kRefMass 73.7");
    const FitBody bb = fitFromShape(spec(30, 1.79f, 0, 0), figureShape(Figure::Bodybuilder));
    within(leanOf(bb) / sq(1.79f), 25, 30.5, "other: lean index of a bodybuilder, 25.1 tested .. over 30 with drugs");
    const FitBody bw = fitFromShape(spec(30, 1.65f, 1, 0), figureShape(Figure::Bodybuilder));
    within(leanOf(bw) / sq(1.65f), 18, 23.5, "other: of a woman, 18.3 +- 1.4 tested (the figure is over that)");
    FitBody mean = fitFromSpec(spec(43, 1.76f, 0, 28));
    within(muscleOf(mean) / massOf(mean), .33, .44, "own:   muscle of the mean man, 38.4% (Janssen)");
    mean = fitFromSpec(spec(43, 1.63f, 1, 26));
    within(muscleOf(mean) / massOf(mean), .25, .35, "own:   of the mean woman, 30.6%");
    // Mifflin-St Jeor.
    within(restingKcal(fit), .95 * (10 * massOf(fit) + 6.25 * 179 - 145), 1.05 * (10 * massOf(fit) + 6.25 * 179 - 145), "rest of the man, 5% round Mifflin");
    const FitBody w = fitFromShape(spec(30, 1.63f, 1, 0), FigureShape());
    within(restingKcal(w), .95 * (10 * massOf(w) + 6.25 * 163 - 311), 1.05 * (10 * massOf(w) + 6.25 * 163 - 311), "of the woman");
}

static void testBooks() {
    std::printf("[nothing appears and nothing is lost]\n");
    double worst = 0, worstMass = 0, unmet = 0;
    for (int who = 0; who < 24; ++who) {
        FitBody b = figurePerson((Figure)(who % (int)Figure::Count), 100u + (uint32_t)who).body;
        const double e0 = energyIn(b);
        FitLedger k;
        Routine r;
        r.kcal = 1.0f + 450.0f * (float)(who % 11);
        r.sets = (float)(who % 4) * 7.0f; r.day = (float)(who % 3) * .7f; r.cardio = (float)(who % 5);
        for (int w = 0; w < 30; ++w) {
            if (w % 5 == 0) eat(b, foodOf(Food::Burger), &k);
            live(b, 7 * kDay + 12.3, routine(b, r), FitRules(), &k);
        }
        worst = std::max(worst, std::fabs(k.eaten + k.unmet - k.spent - k.stored) / std::max(k.spent, 1.0));
        worst = std::max(worst, std::fabs(energyIn(b) - e0 - k.stored) / std::max(k.spent, 1.0));
        worstMass = std::max(worstMass, std::fabs(massOf(b) - b.fat - leanOf(b)));
        unmet = std::max(unmet, k.unmet);
    }
    check(worst < 1e-6, "eaten + missing = spent + stored = change of the body, share of spent", worst);
    check(worstMass < 1e-9, "fat + lean = the scales, kg", worstMass);
    check(unmet > 0, "somebody in it did starve to the end (the check covers it)", unmet);
}

static void testStill() {
    std::printf("[an ordinary life changes nobody]\n");
    double most = 0, lifter = 0;
    for (uint32_t i = 0; i < 60; ++i) {
        uint32_t rng = 7 + i * 977;
        const FitPerson p = randomFit(rng, Place::Street, 0);
        FitBody b = p.body;
        for (int w = 0; w < 26; ++w) live(b, 7 * kDay, routine(b, Routine()));
        // Half a year older is allowed to cost a little.
        most = std::max(most, std::fabs(massOf(b) - massOf(p.body)));
    }
    check(most < 0.8, "60 people of the street, half a year, worst change of weight, kg", most);
    FitBody b = figurePerson(Figure::Bodybuilder, 5, 0).body;
    const double m0 = muscleOf(b);
    Routine r;
    r.sets = 18; r.sessions = 2; r.protein = 1.8f;
    for (int w = 0; w < 52; ++w) live(b, 7 * kDay, routine(b, r));
    lifter = muscleOf(b) / m0;
    within(lifter, .95, 1.05, "a bodybuilder who goes on training keeps it for a year, share");
}

// ---------------------------------------------------------------------------
static void testStudies() {
    std::printf("[measured people]\n");
    {   // Bouchard 1990: 1000 kcal over, 84 of 100 days.
        FitBody b = fitFromSpec(spec(21, 1.75f, 0, 19.7f));
        const double m = massOf(b), f = b.fat;
        const Living base = routine(b, Routine());
        Living over = base;
        over.kcal += 1000.0f / 24;
        for (int d = 0; d < 100; ++d) live(b, kDay, d % 25 < 21 ? over : base);
        within(massOf(b) - m, 4.3, 13.3, "own:   twins, +1000 kcal for 84 days, kg (8.1; 4.3 .. 13.3)");
        within(b.fat - f, 3.5, 7.3, "own:   of it fat (5.4 +- 1.9)");
        within(massOf(b) - m - (b.fat - f), 1.2, 4.2, "own:   of it lean (2.7 +- 1.5)");
    }
    {   // CALERIE 2: 11.9% less for two years, index 25, two thirds women.
        double kg = 0, fat = 0;
        for (int i = 0; i < 10; ++i) {
            const float fem = i < 7 ? 1.0f : 0.0f;
            FitBody b = fitFromSpec(spec(38, fem > 0 ? 1.65f : 1.78f, fem, 25.1f));
            const FitBody a = b;
            Routine r;
            r.kcal = (float)keepKcal(b, .42f) * (1 - .119f);
            const Living l = routine(b, r);
            live(b, 730 * kDay, l);
            kg += (massOf(b) - massOf(a)) / 10; fat += (b.fat - a.fat) / 10;
        }
        within(kg, -10.5, -5.5, "own:   CALERIE, two years of 12% less, kg (-7.6)");
        within(fat, -8.0, -4.0, "own:   of it fat (-5.4)");
        within(kg - fat, -3.0, -1.2, "own:   of it lean (-2.0)");
    }
    {   // Minnesota: 24 weeks on about 1570 kcal with much walking.
        FitBody b = fitFromSpec(spec(25, 1.78f, 0, 22.1f));
        const double m = massOf(b), rest = restingKcal(b);
        Routine r;
        r.kcal = 1570; r.protein = .75f;
        // They walked and worked as told at first and did as little as they could later.
        for (float day : { 1.7f, 1.0f, .8f }) { r.day = day; live(b, 56 * kDay, routine(b, r)); }
        within(massOf(b) / m, .70, .80, "own:   Minnesota, weight left after 24 weeks (53.2 of 70 = .76)");
        within(b.fat, 1.9, 5.0, "own:   fat left, kg (3.3)");
        within(restingKcal(b) / rest, .55, .85, "own:   rest left (.60; the model does not save so hard)");
        check(!wastingAway(b), "own:   thin, and alive", b.fat);
    }
    {   // Hall 2011: 100 kJ a day is a kilogram in the end, half of it in a year.
        FitBody b = fitFromSpec(spec(35, 1.76f, 0, 28));
        const double m = massOf(b);
        Routine r;
        r.kcal = (float)keepKcal(b) - 239;
        const Living l = routine(b, r);
        live(b, 365 * kDay, l);
        const double year = m - massOf(b);
        live(b, 1460 * kDay, l);
        within(m - massOf(b), 7, 13, "other: 1 MJ less a day, five years, kg (10)");
        within(year / (m - massOf(b)), .40, .70, "other: share of it in the first year (.5)");
    }
    {   // Training.
        FitBody b = fitFromSpec(spec(24, 1.78f, 0, 24));
        const double l0 = leanOf(b), f0 = b.fat;
        Routine r;
        r.sets = 14; r.sessions = 2; r.protein = 1.6f; r.surplus = 150;
        for (int w = 0; w < 12; ++w) live(b, 7 * kDay, routine(b, r));
        within(leanOf(b) - l0, 1.0, 2.4, "own:   12 weeks of lifting, lean kg (1.4 - 1.6; quartiles 1 .. 2)");
        for (int w = 12; w < 52; ++w) live(b, 7 * kDay, routine(b, r));
        const double y1 = leanOf(b) - l0;
        for (int w = 52; w < 104; ++w) live(b, 7 * kDay, routine(b, r));
        const double y2 = leanOf(b) - l0;
        within(y1, 4, 9, "a year of lifting, lean kg (coaches: 5 - 10 for a beginner)");
        within(y2, 7, 14, "two years");
        check(y2 - y1 < .8 * y1, "the second year gives less than the first", (y2 - y1) / y1);
        within(leanOf(b) / sq(1.78f), 20, 25, "own:   still under the lean index of 25 (Kouri)");
        within(b.fat - f0, -2, 9, "fat that came with it, kg");
        r.surplus = 0;
        for (int w = 0; w < 9 * 52; ++w) live(b, 7 * kDay, routine(b, r));
        within(leanOf(b) / sq(1.78f), 22.5, 26.5, "own:   eleven years: about the limit of 25");
    }
    {   // The player may pass the natural limit, and comes back without help.
        FitBody own = fitFromSpec(spec(24, 1.80f, 0, 24)), helped = own;
        beyondNature(helped, true);
        Routine r;
        r.sets = 20; r.protein = 1.8f;
        for (int w = 0; w < 6 * 52; ++w) { live(own, 7 * kDay, routine(own, r)); live(helped, 7 * kDay, routine(helped, r)); }
        const double most = muscleOf(helped);
        check(most > muscleOf(own) + 6, "six years with help against without, kg of muscle more", most - muscleOf(own));
        within(shapeOf(helped).muscle[kChestMuscles], 1.6, 2.0, "with help the chest gets to a bodybuilder's (1.9)");
        beyondNature(helped, false);
        for (int w = 0; w < 3 * 52; ++w) { live(own, 7 * kDay, routine(own, r)); live(helped, 7 * kDay, routine(helped, r)); }
        within(muscleOf(helped) - muscleOf(own), -1, 2.5, "three years after the help ended, kg over the natural twin");
    }
    {   // Murphy and Koehler: 500 kcal under takes the gain away.
        FitBody b = fitFromSpec(spec(28, 1.78f, 0, 27));
        const double l0 = leanOf(b);
        Routine r;
        r.sets = 12; r.protein = 1.6f; r.surplus = -500;
        for (int w = 0; w < 12; ++w) live(b, 7 * kDay, routine(b, r));
        within(leanOf(b) - l0, -1.2, .6, "other: lifting on 500 kcal under: no gain (0)");
        FitBody c = fitFromSpec(spec(28, 1.78f, 0, 27));
        r.sets = 0; r.protein = .8f;
        for (int w = 0; w < 12; ++w) live(c, 7 * kDay, routine(c, r));
        check(leanOf(c) < leanOf(b) - .5, "the same diet without lifting costs more muscle, kg", leanOf(b) - leanOf(c));
    }
    {   // Ninety days in bed.
        FitBody b = fitFromShape(spec(32, 1.78f, 0, 0), shape(.45f, .35f));
        const FitBody a = b;
        Routine r;
        r.day = 0;
        for (int w = 0; w < 3; ++w) live(b, 7 * kDay, routine(b, r));
        within(b.heart, .66, .82, "own:   heart after 3 weeks in bed (.73, Dallas)");
        for (int d = 21; d < 90; ++d) live(b, kDay, routine(b, r));
        within(b.muscle[kThighMuscles] / a.muscle[kThighMuscles], .78, .86, "own:   thighs after 90 days in bed (.82)");
        within(b.muscle[kCalfMuscles] / a.muscle[kCalfMuscles], .66, .76, "own:   calves (.71)");
        for (int w = 0; w < 26; ++w) live(b, 7 * kDay, routine(b, Routine()));
        within(b.muscle[kThighMuscles] / a.muscle[kThighMuscles], .93, 1.02, "half a year on their feet brings them back");
    }
    {   // Overeating for a year.
        FitBody b = fitFromSpec(spec(30, 1.78f, 0, 24));
        const double m = massOf(b), f = b.fat;
        Routine r;
        r.kcal = (float)keepKcal(b) + 500;
        live(b, 365 * kDay, routine(b, r));
        within(massOf(b) - m, 9, 18, "other: 500 kcal over for a year, kg (Hall's rule: 21 in the end, half now)");
        within((b.fat - f) / (massOf(b) - m), .6, .85, "of it fat");
    }
}

// ---------------------------------------------------------------------------
static void testSteps() {
    std::printf("[the length of a step does not matter]\n");
    const FitBody a = fitFromSpec(spec(30, 1.82f, 0, 25));
    Routine r;
    r.sets = 12; r.surplus = 400; r.cardio = 2;
    const Living l = routine(a, r);
    FitBody once = a, frames = a, slow = a, odd = a;
    const double span = 2 * kDay;
    live(once, span, l);
    for (long i = 0; i < 2 * 86400L * 60; ++i) live(frames, 1.0 / 60, l);
    for (long i = 0; i < 2 * 86400L * 12; ++i) live(slow, 1.0 / 12, l);
    double left = span;
    for (int i = 0; left > 0; ++i) { const double t = std::min(left, 0.37 + 911.0 * ((i * 37) % 101) / 101.0); live(odd, t, l); left -= t; }
    check(diff(once, frames) < 1e-6, "two days at 60 frames a second against one call, kg", diff(once, frames));
    check(diff(once, slow) < 1e-6, "at 12 frames", diff(once, slow));
    check(diff(once, odd) < 1e-6, "in steps from a third of a second to a quarter of an hour", diff(once, odd));

    // A real calendar against the same month as one rate.
    FitBody days = a, month = a;
    double kcal = 0;
    const double want = keepKcal(a, .55f) + 300;
    Living up = doing(Act::Stand);
    up.work = .62f;
    double work = 0;
    for (int d = 0; d < 56; ++d) {
        const auto go = [&](double h, const Living& x) { live(days, h * 3600, x); work += h * x.work; };
        go(8, doing(Act::Sleep));
        for (int meal = 0; meal < 3; ++meal) {
            const Meal m{ (float)want / 3, 1.6f * (float)massOf(a) / 3 };
            kcal += m.kcal * eat(days, m);
            if (meal == 1 && d % 7 < 6 && d % 2 == 0) go(1.25, lifting(kWholeBody, .9f)); else go(1.25, up);
            go(3.5, up);
        }
        go(1.75, up);
    }
    Living rate;
    rate.work = (float)(work / (56 * 24));
    rate.kcal = (float)(kcal / (56 * 24));
    rate.protein = 1.6f * (float)massOf(a) / 24;
    rate.sleep = 1.0f / 3;
    Routine three;
    three.sessions = 3; three.sets = 3 * 1.25f * 16 * 1.5f * .9f / kMuscleGroups;      // three times 1.25 hours
    const Living sets = routine(a, three);
    for (int g = 0; g < kMuscleGroups; ++g) rate.sets[g] = sets.sets[g];
    live(month, 56 * kDay, rate);
    const double grown = muscleOf(days) - muscleOf(a);
    check(std::fabs(days.fat - month.fat) < .15, "eight weeks of meals, nights and a gym against one rate: fat, kg", days.fat - month.fat);
    check(std::fabs(muscleOf(days) - muscleOf(month)) < .15 * grown, "muscle, kg", muscleOf(days) - muscleOf(month));

    FitRules quick;
    quick.pace = 30;
    FitBody life = a, game = a;
    r.surplus = 0; r.kcal = (float)keepKcal(a) + 300; r.cardio = r.sets = 0;
    const Living same = routine(a, r);
    live(life, 300 * kDay, same);
    live(game, 10 * kDay + 3 * kDay, same, quick);
    within((massOf(game) - massOf(a)) / (massOf(life) - massOf(a)), .8, 1.35, "ten days (and three more) at pace 30 against 300 days of life");
    const double was = massOf(game);
    double swing = 0;
    for (int h = 0; h < 48; ++h) {
        const double before = massOf(game);
        if (h % 24 == 8 || h % 24 == 13 || h % 24 == 19) eat(game, { (float)keepKcal(game) / 3, 30 }, nullptr);
        live(game, 3600, h % 24 < 7 ? doing(Act::Sleep) : up, quick);
        swing = std::max(swing, std::fabs(massOf(game) - before));
    }
    check(swing < .5, "at pace 30 a meal does not show at once: most in an hour, kg", swing);
    check(std::fabs(massOf(game) - was) < 6, "... nor in two days", massOf(game) - was);
}

static void testLimits() {
    std::printf("[limits, bad numbers, no jumps]\n");
    const float bad[] = { 0, -5, 1e9f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() };
    bool sound = true;
    double jump = 0;
    for (int i = 0; i < 400; ++i) {
        FitBody b = figurePerson((Figure)(i % (int)Figure::Count), (uint32_t)i).body;
        Living l = doing((Act)(i % (int)Act::Count), (float)(i % 3) * .5f);
        l.kcal = i % 7 == 0 ? bad[i % 5] : (float)(i % 13) * 60;
        if (i % 11 == 0) l.work = bad[(i / 11) % 5];
        if (i % 9 == 0) l.sets[i % kMuscleGroups] = bad[(i / 9) % 5];
        FitRules r;
        r.pace = i % 5 == 0 ? 100.0f : i % 17 == 0 ? bad[i % 5] : 1.0f;
        FigureShape s = shapeOf(b);
        for (int k = 0; k < 40; ++k) {
            eat(b, { bad[(i + k) % 5], bad[(i + 2 * k) % 5] });
            // Thirty years in one call only for two of them: it is half a second each.
            const double odd = k ? 0 : i > 10 && bad[i % 5] == 1e9f ? 1e6 : (double)bad[i % 5];
            live(b, k % 8 == 0 ? odd : kFitStep, l, r);
            const FigureShape t = shapeOf(b);
            if (r.pace == 1.0f && k % 8) jump = std::max(jump, (double)shapeStep(s, t));
            s = t;
        }
        live(b, 400 * kDay, l, r);
        const Person p = personOf(b, BodySpec());
        const double m = massOf(b), sh = fatShare(b);
        sound = sound && std::isfinite(m) && m > 25 && m < 420 && sh > .01 && sh < .72 && b.stomach >= 0 && b.fuel >= -1e-6 && std::isfinite(b.heart) &&
                std::isfinite(p.phys.strengthPerKg()) && p.phys.strengthPerKg() > .1f && p.phys.dash > .1f && staminaOf(b) > .05f && staminaOf(b) < 2.5f;
        if (!sound) { std::printf("  person %d: %.1f kg, %.1f%% fat, stomach %.0f fuel %.0f\n", i, m, 100 * sh, b.stomach, b.fuel); break; }
    }
    check(sound, "400 people fed nonsense and a year of it stay people", 1);
    check(jump < .01, "largest change of the picture in ten minutes at pace 1", jump);

    FitBody b = fitFromShape(spec(30, 1.78f, 0, 0), FigureShape());
    double days = 0;
    while (!wastingAway(b) && days < 400) { live(b, kDay, doing(Act::Lie)); ++days; }
    within(days, 45, 90, "other: days without food until nothing is left (hunger strikes: 45 .. 73)");
    float e = 0;
    FitBody g = fitFromSpec(BodySpec());
    for (int i = 0; i < 20; ++i) e += eat(g, foodOf(Food::Burger));
    within(e, 3, 6, "burgers that fit at one sitting");
    FitBody kid = fitFromSpec(spec(9, 0, 1, 0));
    const FitBody was = kid;
    Routine r;
    r.surplus = 900; r.sets = 20;
    live(kid, 200 * kDay, routine(kid, r));
    check(diff(kid, was) == 0, "a child of nine: neither diet nor lifting", diff(kid, was));
}

static void testBody() {
    std::printf("[weight, strength, speed and stamina agree with the picture]\n");
    double mass = 0, lean = 0, force = 0, back = 0;
    for (uint32_t i = 0; i < 500; ++i) {
        uint32_t rng = 31 * i + 1;
        const BodySpec s = randomSpec(rng);
        const Person p = makePerson(s), q = personOf(fitFromSpec(s), s);
        mass = std::max(mass, (double)std::fabs(q.phys.mass / p.phys.mass - 1));
        lean = std::max(lean, (double)std::fabs(q.phys.leanMass() / p.phys.leanMass() - 1));
        force = std::max(force, (double)std::fabs(q.phys.strengthPerKg() / p.phys.strengthPerKg() - 1));
        const FitBody b = fitFromShape(s, shape((float)(i % 21) * .1f, (float)(i % 11) * .2f));
        const FigureShape t = shapeOf(b);
        back = std::max(back, (double)shapeStep(t, shape((float)(i % 21) * .1f, (float)(i % 11) * .2f)));
    }
    check(mass < .001, "500 of the street through kilograms and back: mass", mass);
    check(lean < .06, "lean mass (more only where the survey line leaves no muscle)", lean);
    check(force < .06, "strength", force);
    check(back < .002, "a picture through kilograms and back", back);

    BodySpec s = spec(30, 1.79f, 0, 0);
    const auto of = [&](Figure f) { return personOf(fitFromShape(s, figureShape(f)), s).phys; };
    const auto wind = [&](Figure f) { return staminaOf(fitFromShape(s, figureShape(f))); };
    const Physique o = of(Figure::Ordinary), b = of(Figure::Bodybuilder), m = of(Figure::Strongman), x = of(Figure::Obese), t = of(Figure::Thin);
    const auto total = [](const Physique& p) { return p.strengthPerKg() * p.mass; };
    within(total(b) / total(o), 1.35, 1.8, "a bodybuilder pushes more");
    check(total(m) > total(o) * 1.3 && m.stability() > b.stability() && b.stability() > o.stability(), "a strongman is strong and hardest to tip", m.stability());
    check(wind(Figure::Bodybuilder) < .95f * wind(Figure::Ordinary), "but the muscle costs stamina", wind(Figure::Bodybuilder));
    within(wind(Figure::Obese) / wind(Figure::Ordinary), .45, .70, "other: oxygen per kg at index 40+ (22 of 34 = .65, 20 of 34 = .6)");
    check(x.sprintScale() < .85f * o.sprintScale() && x.speedScale() < o.speedScale() && x.accelScale() < .8f, "a very stout man is slow", x.sprintScale());
    check(total(t) < total(o), "a thin one is weaker", total(t) / total(o));
    // Ten percent more to carry takes 4-5% of the speed.
    FitBody l = fitFromShape(s, FigureShape());
    const float v0 = personOf(l, s).phys.dash;
    l.fat += .1 * massOf(l) / 1.18;
    within(1 - personOf(l, s).phys.dash / v0, .03, .055, "own:   a tenth more weight, share of top speed lost (.04 - .05)");
}

static void testPeople() {
    std::printf("[other people]\n");
    const char* names[] = { "ordinary", "thin", "runner", "athlete", "bodybuilder", "strongman", "stout", "obese" };
    const float lo[] = { 19, 15.5f, 18, 20.5f, 24, 31, 26, 34 }, hi[] = { 27, 21.5f, 25, 29, 33, 49, 37, 58 };
    std::printf("        figure       man: m    kg  index fat%% muscle  woman: m   kg  index fat%% muscle\n");
    for (int f = 0; f < (int)Figure::Count; ++f) {
        double sum[2][5] = {};
        bool good = true;
        int same = 0;
        for (uint32_t i = 0; i < 400; ++i) for (int w = 0; w < 2; ++w) {
            const FitPerson p = figurePerson((Figure)f, 1000 + i, (float)w);
            const double bmi = massOf(p.body) / sq(p.body.height);
            good = good && bmi > lo[f] && bmi < hi[f] && std::fabs(p.who.phys.mass - massOf(p.body)) < .01 && p.who.spec.age >= 17.9f;
            if (!good) { std::printf("  seed %u woman %d index %.1f\n", i, w, bmi); i = 400; break; }
            const double v[5] = { p.body.height, massOf(p.body), bmi, 100 * fatShare(p.body), muscleOf(p.body) };
            for (int k = 0; k < 5; ++k) sum[w][k] += v[k] / 400;
            same += nearestFigure(p.shape) == (Figure)f;
        }
        std::printf("        %-12s", names[f]);
        for (auto& v : sum) std::printf("%8.2f %6.1f %5.1f %4.0f %5.1f", v[0], v[1], v[2], v[3], v[4]);
        std::printf("\n");
        check(good, "index of all 800 inside what such people have", hi[f]);
        within(same / 800.0, .75, 1, "share still told as this figure");
    }

    uint32_t a = 99, b = 99;
    bool exact = true;
    double kg = 0;
    for (int i = 0; i < 3000; ++i) {
        const FitPerson p = randomFit(a, Place::Street, 0);
        const Person q = randomPerson(b);
        exact = exact && a == b && !std::memcmp(&p.who.phys, &q.phys, sizeof(Physique)) && !std::memcmp(&p.who.spec, &q.spec, sizeof(BodySpec));
        kg += q.phys.mass / 3000;
    }
    check(exact, "special = 0: 3000 people of today's street, bit for bit", kg);
    a = b = 99;
    int street = 0, gym = 0, iron = 0, changed = 0;
    for (int i = 0; i < 3000; ++i) {
        const FitPerson p = randomFit(a);
        const Person q = randomPerson(b);
        street += p.figure == Figure::Ordinary;
        changed += p.figure == Figure::Ordinary && std::memcmp(&p.who.phys, &q.phys, sizeof(Physique));
    }
    for (int i = 0; i < 3000; ++i) { gym += randomFit(a, Place::Gym).figure >= Figure::Athlete; iron += randomFit(a, Place::IronGym).figure == Figure::Bodybuilder; }
    within(street / 3000.0, .87, .92, "ordinary people in a street");
    check(changed == 0 && a != b, "... and each of them is who they were", changed);
    within(gym / 3000.0, .55, .67, "trained or heavy ones in a gym");
    within(iron / 3000.0, .40, .50, "bodybuilders among the irons");
    const FitPerson p = figurePerson(Figure::Strongman, 77), q = figurePerson(Figure::Strongman, 77);
    check(!std::memcmp(&p.body.muscle, &q.body.muscle, sizeof(p.body.muscle)) && p.body.fat == q.body.fat, "a seed is a person", massOf(p.body));
}

static void testBytes() {
    std::printf("[bytes]\n");
    double worst = 0, later = 0, lost = 0;
    bool all = true, caught = true, twice = true;
    for (uint32_t i = 0; i < 2000; ++i) {
        FitBody b = figurePerson((Figure)(i % 8), i).body;
        Living l = routine(b, Routine());
        l.sets[i % kMuscleGroups] = .3f;
        live(b, 3 * kDay + i * 7.7, l);
        uint8_t by[kFitBytes], again[kFitBytes];
        packFit(b, by);
        FitBody c;
        all = all && unpackFit(by, sizeof(by), c);
        packFit(c, again);
        twice = twice && !std::memcmp(by, again, sizeof(by));
        worst = std::max(worst, diff(b, c));
        lost = std::max(lost, std::fabs(b.now.seconds - c.now.seconds));
        if (i % 20 == 0) { live(b, 90 * kDay, l); live(c, 90 * kDay, l); later = std::max(later, std::fabs(massOf(b) - massOf(c))); }
        by[i % kFitBytes] = (uint8_t)(by[i % kFitBytes] ^ (1u << (i % 8)));
        const double fat = c.fat;
        caught = caught && !unpackFit(by, sizeof(by), c) && c.fat == fat;
        uint8_t sb[kShapeBytes];
        const FigureShape s = shapeOf(b);
        packShape(s, sb);
        FigureShape t;
        all = all && unpackShape(sb, sizeof(sb), t);
        lost = std::max(lost, (double)shapeStep(s, t) * .5);
        sb[i % kShapeBytes] = (uint8_t)(sb[i % kShapeBytes] ^ (1u << (i % 8)));
        caught = caught && !unpackShape(sb, sizeof(sb), t);
    }
    check(all, "2000 bodies through the save", 1);
    check(twice, "saving what was loaded gives the same bytes", 1);
    check(worst < .0021, "worst kilogram", worst);
    check(later < .15, "ninety days later, loaded against never saved, kg", later);
    check(lost < .006, "the step that was not full came along; the picture for the net", lost);
    check(caught, "one wrong bit is always seen", 1);
    FitBody c;
    uint8_t zero[kFitBytes] = {};
    check(!unpackFit(zero, sizeof(zero), c) && !unpackFit(nullptr, 0, c) && !unpackFit(zero, 5, c), "rubbish is refused", 0);
}

static void timing() {
    FitBody b = fitFromSpec(BodySpec());
    const Living l = routine(b, Routine());
    const auto t0 = std::chrono::steady_clock::now();
    live(b, 365 * kDay, l);
    const auto t1 = std::chrono::steady_clock::now();
    for (int i = 0; i < 1000000; ++i) live(b, 1.0 / 60, l);
    const auto t2 = std::chrono::steady_clock::now();
    std::printf("[cost] a year at once %.2f ms, a frame %.0f ns, a body %d bytes\n", std::chrono::duration<double, std::milli>(t1 - t0).count(),
                std::chrono::duration<double, std::nano>(t2 - t1).count() / 1e6, (int)sizeof(FitBody));
}

// One man: thin, stout, bodybuilder and back, in numbers.
static void story() {
    std::printf("[one man of 25, 1.80 m: what he does and what becomes of him]\n");
    std::printf("  month  life                    kg  index  fat kg   %%  muscle  shape: fat  arm  chest thigh | strength speed stamina | belly* arm*\n");
    BodySpec s = spec(25, 1.80f, 0, 0);
    FitBody b = fitFromShape(s, figureShape(Figure::Thin));
    beyondNature(b, true);
    int month = 0;
    FigureShape last = shapeOf(b);
    double jump = 0;
    const auto line = [&](const char* what) {
        const FigureShape h = shapeOf(b);
        const Person p = personOf(b, s);
        std::printf("  %5d  %-20s %6.1f  %5.1f  %6.1f %3.0f  %6.1f       %5.2f %5.2f %5.2f %5.2f |  %5.2f   %5.2f  %5.2f   | %5.2f %5.2f\n", month, what, massOf(b),
                    massOf(b) / sq(b.height), b.fat, 100 * fatShare(b), muscleOf(b), h.fat, h.muscle[kUpperArmMuscles], h.muscle[kChestMuscles],
                    h.muscle[kThighMuscles], p.phys.strengthPerKg() * p.phys.mass / kRefMass, p.phys.sprintScale(), staminaOf(b),
                    p.plan.at(BodyZone::Belly).z, p.plan.at(BodyZone::UpperArm).x);
    };
    const auto years = [&](const char* what, int months, int each, const Routine& r) {
        for (int m = 1; m <= months; ++m) {
            for (int d = 0; d < 30; ++d) {
                live(b, kDay, routine(b, r));
                const FigureShape h = shapeOf(b);
                jump = std::max(jump, (double)shapeStep(h, last));
                last = h;
            }
            ++month;
            if (m % each == 0) line(what);
        }
    };
    line("thin");
    Routine r;
    r.surplus = 550; r.day = .8f;
    years("eats, sits", 18, 6, r);
    const double stout = b.fat;
    r = Routine(); r.surplus = -600; r.sets = 14; r.protein = 1.8f; r.cardio = 2;
    years("diet and gym", 12, 4, r);
    r = Routine(); r.surplus = 90; r.sets = 20; r.sessions = 2; r.protein = 1.8f;
    years("trains hard", 48, 12, r);
    r.surplus = -500; r.cardio = 2;
    years("gets ready to show", 6, 3, r);
    const double big = muscleOf(b), dry = fatShare(b);
    r = Routine();
    years("stops", 36, 12, r);
    r.surplus = -350; r.cardio = 5;
    years("runs, eats little", 8, 4, r);
    std::printf("  * thickness of the present body, times the reference man: it knows only the index\n");
    within(stout, 20, 45, "he was stout, kg of fat");
    within(big, 45, 68, "and then a bodybuilder, kg of muscle");
    within(dry, .03, .12, "dry on the stage");
    check(jump < .02, "largest change of the picture in a day", jump);
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "-line")) { story(); return g_fail ? 1 : 0; }
    // A number runs one part alone: 0 scales .. 9 the story.
    void (*const part[])() = { testScales, testBooks, testStill, testStudies, testSteps, testLimits, testBody, testPeople, testBytes, story };
    for (int i = 0; i < 10; ++i) {
        if (argc > 1 && std::atoi(argv[1]) != i) continue;
        const auto t0 = std::chrono::steady_clock::now();
        part[i]();
        std::printf("  (%.1f s)\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    }
    if (argc < 2) timing();
    std::printf(g_fail ? "%d FAILED\n" : "all green\n", g_fail);
    return g_fail ? 1 : 0;
}
