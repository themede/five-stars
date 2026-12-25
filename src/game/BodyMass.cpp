#include "BodyMass.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

enum { Pelvis, Belly, Chest, Head, Upper, Fore, Hand, Thigh, Shin, Foot, kRows };    // limbs: both sides together

// Share of the mass of ordinary grown people, man and woman: de Leva 1996, table 4.
// Its trunk is cut at the breastbone's end and the navel; here at the joints spine_01
// and spine_02 of the rig, so a sixth of the middle goes to the chest and a twentieth down.
constexpr float kShare[2][kRows] = {
    { .1117f + .05f * .1633f, .78f * .1633f, .1596f + .17f * .1633f, .0694f, .0542f, .0324f, .0122f, .2832f, .0866f, .0274f },
    { .1247f + .05f * .1465f, .78f * .1465f, .1545f + .17f * .1465f, .0668f, .0510f, .0276f, .0112f, .2956f, .0962f, .0258f } };

// Where a kilogram of each muscle group lies.
constexpr float kMeat[kMuscleGroups][kRows] = {
    //              pelvis belly chest head  upper fore  hand  thigh shin  foot
    /* neck      */ { 0,    0,   .35f, .65f, 0,    0,    0,    0,    0,    0 },
    /* shoulder  */ { 0,    0,   .45f, 0,    .55f, 0,    0,    0,    0,    0 },
    /* chest     */ { 0,    0,   1,    0,    0,    0,    0,    0,    0,    0 },
    /* back      */ { .06f, .30f,.64f, 0,    0,    0,    0,    0,    0,    0 },
    /* upper arm */ { 0,    0,   0,    0,    .92f, .08f, 0,    0,    0,    0 },
    /* forearm   */ { 0,    0,   0,    0,    .06f, .88f, .06f, 0,    0,    0 },
    /* core      */ { .30f, .60f,.10f, 0,    0,    0,    0,    0,    0,    0 },
    /* glutes    */ { .50f, 0,   0,    0,    0,    0,    0,    .50f, 0,    0 },
    /* thighs    */ { .05f, 0,   0,    0,    0,    0,    0,    .92f, .03f, 0 },
    /* calves    */ { 0,    0,   0,    0,    0,    0,    0,    0,    .95f, .05f } };

// And of the fat put on or lost: belly first (-1), and hips and thighs first (+1).
constexpr float kFat[2][kRows] = {
    { .20f, .30f, .24f, .030f, .055f, .022f, .003f, .13f, .018f, .002f },
    { .27f, .15f, .17f, .025f, .065f, .025f, .003f, .25f, .040f, .002f } };

double mixd(double a, double b, double t) { return a + (b - a) * t; }

} // namespace

BodyMass bodyMassOf(const FitBody& b, const BodyPlan& plan) {
    BodyMass m;
    const float fem = saturate(b.female), age = b.age();
    m.total = (float)massOf(b);

    // The ordinary person of the same bones.
    BodySpec same;
    same.age = age; same.height = b.height; same.female = fem;
    const FitBody usual = fitFromShape(same, FigureShape());
    const double M0 = massOf(usual);

    double kg[kRows];
    const SegmentShares young = segmentShares(age);
    const float grown = saturate((age - 15.0f) / 5.0f), trunk = lerpf(.4346f, .4257f, fem);
    for (int i = 0; i < kRows; ++i) {
        const float full = lerpf(kShare[0][i], kShare[1][i], fem);
        const float limb[kRows] = { young.trunk * full / trunk, young.trunk * full / trunk, young.trunk * full / trunk, young.head,
                                    2 * young.upperArm, 2 * young.forearm, 2 * young.hand, 2 * young.thigh, 2 * young.shin, 2 * young.foot };
        kg[i] = lerpf(limb[i], full, grown) * M0;
    }
    const float place = 0.5f + 0.5f * clampf(b.fatPlace, -1, 1);
    const double more = 1.18 * (b.fat - usual.fat);
    for (int i = 0; i < kRows; ++i) {
        const double least = 0.35 * kg[i];
        kg[i] += more * lerpf(kFat[0][i], kFat[1][i], place);
        for (int g = 0; g < kMuscleGroups; ++g) kg[i] += (b.muscle[g] - usual.muscle[g]) * kMeat[g][i];
        kg[i] = std::max(kg[i], least);
    }
    double sum = 0;
    for (double x : kg) sum += x;
    for (double& x : kg) x *= m.total / sum;

    // Out along the bones: de Leva's centres, from the near joint. The trunk's are
    // the middles of its slices; what is in front of them is the belly and the seat.
    const float fat = shapeOf(b).fat, over = std::max(fat - .3f, 0.0f), front = 1.0f - 0.4f * place;
    const float k = plan.height / kPlanRefHeight;
    const auto put = [&](int i, float x, float y, float z) { m.centre[i] = Vec3(x, y, z); };
    put(0, 0, lerpf(plan.hipY, plan.spine1Y, .52f), (-.012f + .010f * over * front) * k);
    put(1, 0, lerpf(plan.spine1Y, plan.spine2Y, .48f), (.012f + .045f * over * front) * k);
    put(2, 0, lerpf(plan.spine2Y, plan.neckY, .46f), (.004f + .012f * over) * k);
    put(3, 0, lerpf(plan.neckY, plan.height, .50f), .015f * k);
    const float elbow = plan.shoulderY - plan.upperArm, wrist = elbow - plan.forearm;
    for (int s = 0; s < 2; ++s) {
        const float x = s ? 1.0f : -1.0f;
        put(4 + s, x * plan.shoulderX, plan.shoulderY - .577f * plan.upperArm, 0);
        put(6 + s, x * plan.shoulderX, elbow - .458f * plan.forearm, 0);
        put(8 + s, x * plan.shoulderX, wrist - .50f * plan.hand, 0);
        put(10 + s, x * plan.hipX, lerpf(plan.hipY, plan.kneeY, lerpf(.4095f, .3612f, fem)), .004f * k);
        put(12 + s, x * plan.hipX, lerpf(plan.kneeY, plan.ankleY, .443f), -.010f * k);
        put(14 + s, x * plan.hipX, .45f * plan.ankleY, .35f * plan.ballZ);
    }

    // Lengths for the thickness.
    const float len[kRows] = { plan.spine1Y - plan.hipY + .08f * k, plan.spine2Y - plan.spine1Y, plan.neckY - plan.spine2Y, plan.height - plan.neckY,
                               plan.upperArm, plan.forearm, 1.35f * plan.hand, plan.hipY - plan.kneeY, plan.kneeY - plan.ankleY, 1.75f * plan.ballZ };
    Vec3 com;
    for (int i = 0; i < kMassParts; ++i) {
        const int r = i < 4 ? i : 4 + (i - 4) / 2;
        m.kg[i] = (float)(i < 4 ? kg[r] : 0.5 * kg[r]);
        m.share[i] = m.kg[i] / m.total;
        m.thick[i] = std::sqrt(m.kg[i] / (1050.0f * PI * std::max(len[r], 0.02f)));
        com = com + m.centre[i] * m.share[i];
    }
    m.com = com;
    return m;
}

BodyMass bodyMassOf(const FitBody& b, const BodySpec& who) { return bodyMassOf(b, makePerson(specOf(b, who)).plan); }
BodyMass bodyMassOf(const BodySpec& who, const FigureShape& shape) { return bodyMassOf(fitFromShape(who, shape), who); }

} // namespace pm
