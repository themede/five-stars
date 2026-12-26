// The horses of the park patrol, and Copter Two. See CityPoliceKit.h.
#include "CityPoliceKit.h"
#include "FolkBody.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace nymesh;
namespace {
constexpr float kShoulder = .56f, kHaunch = -.58f;                          // where the legs hang from, along z
constexpr float kHigh = 1.06f, kUp = .52f, kLow = .52f;                     // over the ground; the two halves of a leg

struct Loop { Vec3 c, up; float wide, high; };
void hide(SimpleMeshData& m, const std::vector<Loop>& s, const Vec3& col, int n = 14) {
    auto on = [&](size_t i, int j) { const float a = TWO_PI * (float)j / (float)n; return s[i].c + Vec3(std::sin(a) * s[i].wide, 0, 0) + s[i].up * (std::cos(a) * s[i].high); };
    for (size_t i = 0; i + 1 < s.size(); ++i) for (int j = 0; j < n; ++j) { const Vec3 a = on(i, j), b = on(i, j + 1), c = on(i + 1, j + 1), d = on(i + 1, j); facing(m, (a + b + c + d) * .25f - (s[i].c + s[i + 1].c) * .5f, a, b, c, d, col); }
    for (int e = 0; e < 2; ++e) { const size_t i = e ? s.size() - 1 : 0, o = e ? i - 1 : 1; for (int j = 0; j < n; ++j) tri(m, s[i].c - s[o].c, s[i].c, on(i, j), on(i, j + 1), col); }
}
}

PoliceStable::PoliceStable() {
    static const Vec3 coat[kCoats] = { Vec3(.20f, .10f, .05f), Vec3(.40f, .38f, .35f), Vec3(.06f, .05f, .045f) }, mane[kCoats] = { Vec3(.03f, .025f, .02f), Vec3(.55f, .53f, .49f), Vec3(.03f, .028f, .026f) };
    const Vec3 leather(.10f, .05f, .025f), cloth(.02f, .03f, .08f), brass(.62f, .44f, .14f), up(0, 1, 0);
    models.resize((size_t)(kPieces * kCoats));
    for (int c = 0; c < kCoats; ++c) {
        NyPart* p[kPieces];
        for (int i = 0; i < kPieces; ++i) { p[i] = &models[(size_t)(c * kPieces + i)].part; p[i]->range = 170.0f; }
        // ---- the trunk, its saddle, its tail ----
        SimpleMeshData& t = p[0]->of(NySkin::Plaster);
        hide(t, { { Vec3(0, 1.32f, -.92f), up, .07f, .10f }, { Vec3(0, 1.30f, -.86f), up, .19f, .21f }, { Vec3(0, 1.27f, -.62f), up, .270f, .285f }, { Vec3(0, 1.21f, -.18f), up, .285f, .300f }, { Vec3(0, 1.20f, .20f), up, .270f, .300f }, { Vec3(0, 1.26f, .52f), up, .235f, .300f }, { Vec3(0, 1.28f, .72f), up, .16f, .22f }, { Vec3(0, 1.30f, .80f), up, .06f, .10f } }, coat[c]);
        for (float e : { -1.0f, 1.0f }) { ball(t, Vec3(e * .155f, 1.12f, kShoulder), Vec3(.115f, .27f, .17f), coat[c], 8, 12); ball(t, Vec3(e * .165f, 1.17f, kHaunch), Vec3(.125f, .29f, .24f), coat[c], 8, 12); }
        hide(t, { { Vec3(0, 1.43f, -.88f), Vec3(0, 0, 1), .035f, .035f }, { Vec3(0, 1.30f, -1.02f), Vec3(0, 0, 1), .050f, .050f }, { Vec3(0, .95f, -1.07f), Vec3(0, 0, 1), .070f, .065f }, { Vec3(0, .60f, -1.05f), Vec3(0, 0, 1), .045f, .045f }, { Vec3(0, .50f, -1.05f), Vec3(0, 0, 1), .01f, .01f } }, mane[c], 9);
        // A dark blue cloth with a pale edge, the saddle, stirrups, a blanket roll.
        for (int k = 0; k < 2; ++k) {
            const float g = k ? .004f : 0.0f, z0 = -.42f + (k ? .025f : 0.0f), z1 = .30f - (k ? .025f : 0.0f), low = k ? 1.9f : 2.0f;
            for (int j = 0; j < 14; ++j) {
                auto at = [&](int i, float z) { const float a = -low + 2.0f * low * (float)i / 14.0f; return Vec3(std::sin(a) * (.296f + g), 1.205f + std::cos(a) * (.314f + g), z); };
                const Vec3 a = at(j, z0), b = at(j + 1, z0), d = at(j, z1), f = at(j + 1, z1);
                facing(t, (a + b) * .5f - Vec3(0, 1.205f, z0), a, b, f, d, k ? cloth : Vec3(.55f, .55f, .52f));
            }
        }
        hide(t, { { Vec3(0, 1.58f, -.30f), up, .10f, .035f }, { Vec3(0, 1.545f, -.24f), up, .175f, .050f }, { Vec3(0, 1.520f, -.05f), up, .150f, .035f }, { Vec3(0, 1.545f, .10f), up, .11f, .045f }, { Vec3(0, 1.590f, .16f), up, .045f, .035f } }, leather, 12);
        for (float e : { -1.0f, 1.0f }) {
            block(t, Vec3(e * .305f, 1.27f, .02f), Vec3(.010f, 0, 0), Vec3(e * .02f, .22f, 0), Vec3(0, .02f, .15f), leather);
            beam(t, Vec3(e * .325f, 1.12f, .02f), Vec3(e * .355f, .90f, .04f), .010f, leather * .8f);
            SimpleMeshData& i = p[0]->of(NySkin::Metal);
            beam(i, Vec3(e * .355f, .90f, .04f), Vec3(e * .315f, .78f, .04f), .008f, Vec3(.5f, .5f, .52f)); beam(i, Vec3(e * .355f, .90f, .04f), Vec3(e * .405f, .78f, .04f), .008f, Vec3(.5f, .5f, .52f)); box(i, Vec3(e * .36f, .775f, .04f), Vec3(.052f, .008f, .030f), Vec3(.5f, .5f, .52f));
        }
        rod(t, Vec3(-.21f, 1.62f, -.40f), Vec3(.21f, 1.62f, -.40f), .058f, .058f, Vec3(.09f, .10f, .13f), 10);
        // ---- neck and head, about the withers: the model's origin is there ----
        SimpleMeshData& h = p[1]->of(NySkin::Plaster);
        const Vec3 o(0, 1.36f, .60f), n0 = normalize(Vec3(0, .62f, -.78f)), n1 = normalize(Vec3(0, .50f, -.87f)), n2 = normalize(Vec3(0, .86f, .5f));
        auto L = [&](float y, float z, const Vec3& u, float w, float k) { return Loop{ Vec3(0, y, z) - o, u, w, k }; };
        hide(h, { L(1.30f, .52f, n0, .165f, .27f), L(1.52f, .76f, n0, .125f, .215f), L(1.78f, .95f, n1, .090f, .155f), L(1.99f, 1.07f, n1, .076f, .115f) }, coat[c]);
        hide(h, { L(2.05f, .99f, n2, .060f, .070f), L(2.01f, 1.09f, n2, .100f, .125f), L(1.88f, 1.19f, n2, .084f, .110f), L(1.74f, 1.28f, n2, .061f, .080f), L(1.63f, 1.35f, n2, .060f, .064f), L(1.60f, 1.37f, n2, .030f, .035f) }, coat[c]);
        for (float e : { -1.0f, 1.0f }) {
            rod(h, Vec3(e * .055f, 2.09f, 1.00f) - o, Vec3(e * .075f, 2.24f, 1.01f) - o, .034f, .004f, coat[c], 7);
            ball(h, Vec3(e * .084f, 2.00f, 1.16f) - o, Vec3(.018f, .022f, .024f), Vec3(.01f, .01f, .01f), 5, 8); ball(h, Vec3(e * .046f, 1.65f, 1.38f) - o, Vec3(.012f, .016f, .012f), Vec3(.01f, .01f, .01f), 4, 6);
            // Bridle and reins; the reins end at the rider's hands.
            beam(h, Vec3(e * .100f, 1.99f, 1.12f) - o, Vec3(e * .066f, 1.74f, 1.29f) - o, .008f, leather); beam(h, Vec3(e * .068f, 1.72f, 1.29f) - o, Vec3(e * .05f, 1.76f, .30f) - o, .007f, leather);
            ball(p[1]->of(NySkin::Metal), Vec3(e * .070f, 1.72f, 1.29f) - o, Vec3(.008f, .018f, .018f), brass, 4, 8);
        }
        const Vec3 crest[] = { Vec3(0, 2.14f, 1.03f), Vec3(0, 1.95f, .84f), Vec3(0, 1.75f, .66f), Vec3(0, 1.55f, .46f) };
        for (int i = 0; i < 3; ++i) block(h, (crest[i] + crest[i + 1]) * .5f + Vec3(.030f, -.055f, .02f) - o, Vec3(.026f, 0, 0), normalize(cross(crest[i + 1] - crest[i], Vec3(1, 0, 0))) * .085f, (crest[i + 1] - crest[i]) * .53f, mane[c]);
        // ---- legs: hung from the origin, down -y ----
        for (int k = 0; k < 2; ++k) {
            const float g = k ? 1.22f : 1.0f;
            hide(p[2 + 2 * k]->of(NySkin::Plaster), { { Vec3(0, .10f, 0), Vec3(0, 0, 1), .075f * g, .105f * g }, { Vec3(0, -.12f, 0), Vec3(0, 0, 1), .072f * g, .095f * g }, { Vec3(0, -.36f, 0), Vec3(0, 0, 1), .052f, .062f }, { Vec3(0, -kUp - .02f, 0), Vec3(0, 0, 1), .050f, .058f } }, coat[c], 10);
            SimpleMeshData& l = p[3 + 2 * k]->of(NySkin::Plaster);
            hide(l, { { Vec3(0, .02f, 0), Vec3(0, 0, 1), .048f, .056f }, { Vec3(0, -.14f, 0), Vec3(0, 0, 1), .034f, .042f }, { Vec3(0, -.34f, 0), Vec3(0, 0, 1), .033f, .040f }, { Vec3(0, -.41f, .008f), Vec3(0, 0, 1), .040f, .048f } }, c == 1 ? coat[c] * .75f : c == 0 ? coat[c] * .35f : coat[c], 10);
            hide(l, { { Vec3(0, -.41f, .012f), Vec3(0, 0, 1), .042f, .050f }, { Vec3(0, -kLow + .002f, .030f), Vec3(0, 0, 1), .058f, .070f } }, Vec3(.045f, .035f, .03f), 10);
        }
    }
}
void PoliceStable::add(const PoliceMount& h, double seconds) {
    const size_t base = (size_t)(h.coat % kCoats) * kPieces;
    const bool trot = h.speed > 2.4f;
    const float stride = trot ? 2.3f : 1.7f, duty = trot ? .46f : .62f, on = saturate(h.speed / .7f), w = TWO_PI * h.travel / stride;
    // relief: on a slope each hoof is on its own ground, and the trunk so much lower that the lowest reaches it.
    const Vec3 ahead(std::sin(h.yaw), 0, std::cos(h.yaw)), aside(ahead.z, 0, -ahead.x);
    const bool hill = Land::street && h.pos.y > .01f;
    auto under = [&](float x, float z) { const Vec3 p = h.pos + aside * x + ahead * z; return hill ? Land::streetAt(p.x, p.z) - Land::streetAt(h.pos.x, h.pos.z) : 0.0f; };
    float dip = 0.0f;
    if (hill) for (float x : { -.15f, .15f }) for (float z : { kHaunch, kShoulder }) dip = std::min(dip, under(x, z));
    const float bob = dip + on * (trot ? .030f : .012f) * std::sin(2.0f * w), t = (float)std::fmod(seconds, 7200.0);
    const Mat4 at = matFromQuatPos(Quat::rotY(h.yaw), h.pos);
    models[base].at.push_back(matFromQuatPos(Quat::rotX(on * .008f * std::sin(w)), Vec3(0, bob, 0)) * at);
    // The head nods twice a stride at a walk; standing it looks about and shakes off a fly.
    const float idle = 1.0f - on, look = h.head + idle * .35f * folk::drift(t, h.seed + 5, 6.0f, 1.5f), nod = on * .055f * std::sin(2.0f * w + .6f) + idle * (.10f + .10f * folk::drift(t, h.seed + 6, 7.0f, 2.0f));
    models[base + 1].at.push_back(matFromQuatPos(Quat::rotY(look * .7f) * Quat::rotX(nod), Vec3(0, 1.36f + bob, .60f)) * at);
    // At a walk each foot comes down by itself, at a trot two across from each other.
    static const float walk[4] = { .25f, .75f, .0f, .5f }, pair[4] = { 0, .5f, .5f, 0 };            // fore left, fore right, hind left, hind right
    for (int i = 0; i < 4; ++i) {
        const bool hind = i > 1;
        const float side = i & 1 ? 1.0f : -1.0f, p = wrap01(h.travel / stride + (trot ? pair[i] : walk[i])), reach = duty * stride * .5f;
        float z, lift = 0.0f;
        if (p < duty) z = reach - p * stride; else { const float v = (p - duty) / (1.0f - duty); z = lerpf(-reach, reach, smoothstep01(v)); lift = (trot ? .20f : .11f) * std::sin(PI * v); }
        z = z * on + idle * (i == 3 ? -.10f : 0.0f);
        const Vec3 hip(side * .155f, kHigh + bob, hind ? kHaunch : kShoulder);
        Vec3 foot(side * .150f, .005f + lift * on + idle * (i == 3 ? .015f : 0.0f), (hind ? kHaunch - .05f : kShoulder + .02f) + z);
        foot.y += under(foot.x, foot.z);
        // Two bones to a point; a fore knee bends ahead, a hock behind.
        const Vec3 d = foot - hip;
        const float len = clampf(length(d), .3f, kUp + kLow - .002f), a = std::acos(clampf((kUp * kUp + len * len - kLow * kLow) / (2.0f * kUp * len), -1.0f, 1.0f)), swing = std::atan2(d.z, -d.y);
        const float th = swing + (hind ? -a : a);
        const Vec3 knee = hip + Vec3(0, -std::cos(th), std::sin(th)) * kUp, rest = foot - knee;
        const float th2 = std::atan2(rest.z, -rest.y);
        models[base + (hind ? 4 : 2)].at.push_back(matFromQuatPos(Quat::rotX(-th), hip) * at);
        models[base + (hind ? 5 : 3)].at.push_back(matFromQuatPos(Quat::rotX(-th2), knee) * at);
    }
}

// ---- Copter Two: four seats, a long tail, a lamp under the chin; the origin under the mast, level with the floor ----
PoliceHangar::PoliceHangar() {
    models.resize(5);
    const Vec3 up(0, 1, 0), blue(.025f, .045f, .13f), white(.62f, .63f, .64f), dark(.03f, .03f, .035f), steel(.38f, .39f, .41f);
    NyPart& b = models[0].part;
    SimpleMeshData& m = b.of(NySkin::Metal);
    const std::vector<Loop> hull = { { Vec3(0, .55f, 2.35f), up, .10f, .10f }, { Vec3(0, .58f, 2.20f), up, .42f, .36f }, { Vec3(0, .68f, 1.70f), up, .68f, .60f }, { Vec3(0, .78f, 1.00f), up, .80f, .78f }, { Vec3(0, .82f, .10f), up, .82f, .84f }, { Vec3(0, .92f, -.90f), up, .70f, .74f }, { Vec3(0, 1.08f, -1.70f), up, .36f, .40f }, { Vec3(0, 1.16f, -2.30f), up, .20f, .22f } };
    hide(m, hull, blue, 20);
    // A pane follows the hull: from z0 to z1, between two angles from the top.
    auto pane = [&](float side, float z0, float z1, float a0, float a1) {
        auto at = [&](float z, float a) {
            size_t i = 0;
            while (i + 2 < hull.size() && hull[i + 1].c.z > z) ++i;
            const float k = saturate((hull[i].c.z - z) / (hull[i].c.z - hull[i + 1].c.z));
            const Vec3 c = lerp(hull[i].c, hull[i + 1].c, k);
            return Vec3(side * std::sin(a) * (lerpf(hull[i].wide, hull[i + 1].wide, k) + .022f), c.y + std::cos(a) * (lerpf(hull[i].high, hull[i + 1].high, k) + .022f), z);
        };
        for (int i = 0; i < 6; ++i) for (int j = 0; j < 5; ++j) {
            const float za = lerpf(z0, z1, (float)i / 6), zb = lerpf(z0, z1, (float)(i + 1) / 6), aa = lerpf(a0, a1, (float)j / 5), ab = lerpf(a0, a1, (float)(j + 1) / 5);
            facing(b.glass, Vec3(side * std::sin(aa + .1f), std::cos(aa + .1f), .5f), at(za, aa), at(zb, aa), at(zb, ab), at(za, ab), Vec3(.05f, .07f, .09f));
        }
    };
    hide(m, { { Vec3(0, 1.16f, -2.20f), up, .20f, .21f }, { Vec3(0, 1.30f, -4.40f), up, .125f, .13f }, { Vec3(0, 1.42f, -6.40f), up, .08f, .085f }, { Vec3(0, 1.43f, -6.60f), up, .02f, .02f } }, white, 12);
    hide(m, { { Vec3(0, 1.62f, .95f), up, .16f, .10f }, { Vec3(0, 1.76f, .55f), up, .36f, .26f }, { Vec3(0, 1.80f, -.40f), up, .38f, .30f }, { Vec3(0, 1.62f, -1.35f), up, .18f, .16f } }, blue * .8f, 14);
    rod(m, Vec3(0, 1.95f, 0), Vec3(0, 2.52f, 0), .07f, .055f, steel, 10);
    // Glass: a bubble in two halves, doors, a strip of white along the side.
    for (float e : { -1.0f, 1.0f }) {
        pane(e, 2.22f, 1.22f, .05f, 1.45f); pane(e, 1.10f, .42f, .62f, 1.45f); pane(e, .32f, -.45f, .62f, 1.45f);
        block(m, Vec3(e * .835f, .56f, .30f), Vec3(.004f, 0, 0), Vec3(0, .045f, 0), Vec3(0, 0, 1.05f), white);
        // Skids.
        rod(m, Vec3(e * .98f, -.42f, 1.65f), Vec3(e * .98f, -.42f, -1.35f), .040f, .040f, steel, 8); rod(m, Vec3(e * .98f, -.42f, 1.65f), Vec3(e * .98f, -.24f, 1.95f), .040f, .030f, steel, 8);
        for (float z : { 1.05f, -.75f }) rod(m, Vec3(e * .98f, -.42f, z), Vec3(e * .50f, .18f, z), .032f, .032f, steel, 8);
        block(m, Vec3(e * .48f, 1.36f, -5.35f), Vec3(.40f, 0, 0), Vec3(0, .012f, 0), Vec3(0, 0, .16f), white);
        block(m, Vec3(e * .86f, 1.36f, -5.42f), Vec3(.012f, 0, 0), Vec3(0, .17f, 0), Vec3(0, 0, .20f), blue);
    }
    block(m, Vec3(0, 1.88f, -6.42f), Vec3(.028f, 0, 0), Vec3(0, .55f, -.26f), Vec3(0, .02f, .20f), blue); block(m, Vec3(0, 1.10f, -6.38f), Vec3(.024f, 0, 0), Vec3(0, .32f, .10f), Vec3(0, 0, .15f), blue);
    ball(m, Vec3(.0f, -.06f, 1.75f), Vec3(.17f, .17f, .20f), dark, 7, 12);
    // Rotor: about its hub, four blades that droop a little.
    SimpleMeshData& r = models[1].part.of(NySkin::Metal);
    rod(r, Vec3(0, -.06f, 0), Vec3(0, .07f, 0), .15f, .10f, steel, 10);
    for (int i = 0; i < 4; ++i) { const float a = (float)i * HALF_PI; const Vec3 d(std::sin(a), 0, std::cos(a)), x(d.z, 0, -d.x); block(r, d * 2.75f + Vec3(0, -.03f, 0), x * .125f, Vec3(0, .014f, 0) + x * .02f, d * 2.55f - Vec3(0, .06f, 0), dark); block(r, d * 5.18f + Vec3(0, -.09f, 0), x * .125f, Vec3(0, .015f, 0), d * .14f, Vec3(.60f, .46f, .05f)); }
    SimpleMeshData& q = models[2].part.of(NySkin::Metal);
    rod(q, Vec3(-.05f, 0, 0), Vec3(.06f, 0, 0), .05f, .04f, steel, 8);
    for (int i = 0; i < 2; ++i) block(q, Vec3(.03f, i ? -.46f : .46f, 0), Vec3(.010f, 0, 0), Vec3(0, .42f, 0), Vec3(0, 0, .055f), dark);
    // Red to the left, green to the right, a white one that blinks; and the big one.
    ball(models[3].part.glow, Vec3(-.86f, 1.36f, -5.24f), Vec3(.03f, .03f, .05f), Vec3(1, .05f, .04f), 4, 8); ball(models[3].part.glow, Vec3(.86f, 1.36f, -5.24f), Vec3(.03f, .03f, .05f), Vec3(.05f, 1, .15f), 4, 8); ball(models[3].part.glow, Vec3(0, 2.44f, -6.66f), Vec3(.04f, .05f, .04f), Vec3(1, 1, 1), 4, 8);
    ball(models[4].part.glow, Vec3(0, -.08f, 1.92f), Vec3(.13f, .13f, .05f), Vec3(.92f, .96f, 1), 6, 12);
    for (NyModel& k : models) { k.part.range = 900.0f; k.part.lit = true; }
}
void PoliceHangar::show(const PoliceCopter* c, double seconds) {
    for (NyModel& m : models) m.at.clear();
    if (!c) return;
    const Mat4 at = matFromQuatPos(Quat::rotY(c->yaw) * Quat::rotX(c->pitch) * Quat::rotZ(-c->roll), c->pos);
    models[0].at.push_back(at);
    models[1].at.push_back(matFromQuatPos(Quat::rotY(c->spin), Vec3(0, 2.55f, 0)) * at);
    models[2].at.push_back(matFromQuatPos(Quat::rotX(c->spin * 5.0f), Vec3(.10f, 1.42f, -6.42f)) * at);
    if (std::fmod(seconds, 1.1) < .75) models[3].at.push_back(at);
    if (c->light) models[4].at.push_back(at);
}

} // namespace pm
