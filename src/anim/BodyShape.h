// =============================================================================
//  BodyShape.h - how much muscle and fat a body carries, and where.
//
//  One vocabulary for both sides: the forge builds the flesh from it
//  (forge/lib/anatomy), the game changes it when a person eats, starves, trains
//  or lies in bed (src/game/Fitness.h). Bones and height are not here: weight
//  changes neither.
//
//  Scales. The words are the contract; the percentages are from general
//  knowledge and are for src/game/Fitness.* to check against published ones.
//      muscle  0 wasted   .5 ordinary fit   1 athlete   2 competition bodybuilder
//      fat     0 dry (6% of a man's mass, 13% of a woman's)   .3 lean (15, 23)
//              1 stout (33, 41)   2 very obese (52, 58)
//
//  Plain data and inline on purpose: links with nothing. Not called BodyShape:
//  that is the sixteen capsules of src/touch/BodyShape.h, and the game sees both.
//  Plan: docs/anatomy/PLAN.md, section 9.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

enum MuscleGroup : uint8_t { kNeckMuscles, kShoulderMuscles, kChestMuscles, kBackMuscles, kUpperArmMuscles, kForearmMuscles,
                             kCoreMuscles, kGluteMuscles, kThighMuscles, kCalfMuscles, kMuscleGroups };
constexpr float kMaxMuscle = 2.0f, kMaxFat = 2.0f;

struct FigureShape {
    float muscle[kMuscleGroups] = { .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f };
    float fat = .3f;
    float fatPlace = 0;          // where it settles: -1 belly first .. +1 hips and thighs first
    void setMuscle(float m) { for (float& x : muscle) x = m; }
};

// Share of the mass that is fat, 0..1.
inline float fatShareOf(float fat, float female) {
    const float f = clampf(fat, 0, kMaxFat), at[4] = { 0, .3f, 1, 2 }, man[4] = { .06f, .15f, .33f, .52f }, woman[4] = { .13f, .23f, .41f, .58f };
    int i = 0; while (i < 2 && f > at[i+1]) ++i;
    const float t = (f - at[i])/(at[i+1] - at[i]);
    return lerpf(lerpf(man[i], man[i+1], t), lerpf(woman[i], woman[i+1], t), saturate(female));
}

// Figures to start a person from: the hero, a guard, a man at the gym.
enum class Figure : uint8_t { Ordinary, Thin, Runner, Athlete, Bodybuilder, Strongman, Stout, Obese, Count };
inline FigureShape figureShape(Figure f) {
    FigureShape s;
    switch (f) {
        case Figure::Thin:        s.setMuscle(.15f); s.fat = .12f; break;
        case Figure::Runner:      s.setMuscle(.45f); s.muscle[kThighMuscles] = s.muscle[kCalfMuscles] = .8f; s.fat = .1f; break;
        case Figure::Athlete:     s.setMuscle(1.f); s.fat = .18f; break;
        case Figure::Bodybuilder: s.setMuscle(1.9f); s.muscle[kNeckMuscles] = 1.5f; s.muscle[kCoreMuscles] = 1.4f; s.fat = .04f; break;
        case Figure::Strongman:   s.setMuscle(1.6f); s.muscle[kCoreMuscles] = 2.f; s.fat = .9f; s.fatPlace = -.6f; break;
        case Figure::Stout:       s.fat = 1.f; break;
        case Figure::Obese:       s.setMuscle(.6f); s.fat = 1.8f; break;
        default: break;
    }
    return s;
}

} // namespace pm
