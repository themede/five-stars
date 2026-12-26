// species.h - the five street trees of New York, each with the outline it is known by:
// the plane's broad uneven dome, the elm's vase, the locust's open flat layers, the pin
// oak's pyramid with its lower boughs hanging, the pear's dense narrow egg.
//
// A scaffold of limbs that fork and thin is laid by hand (well, by dice); the crown then
// grows out of it towards CLUMPS, not towards an evenly filled ball: leaves come in masses
// with a lit top and a dark underside, and the sky shows between them.
#pragma once
#include "grow.h"

// ------------------------------------------------------------------ limbs --
static Vec3 heading(float az, float el) { return Vec3(std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)); }
static Vec3 bentAway(const Vec3& d, const Vec3& side, float a) { return normalize(d * std::cos(a) + side * std::sin(a)); }

// How a limb of this kind goes on.
struct Fork { float keep = .78f, side = .62f;        // lengths of the two that follow, of this one
              float straight = .30f, away = .72f;     // how far off its line each of them goes
              float flat = .6f;                       // 1: they spread level, 0: any way round
              Vec3 pull = Vec3(0, .1f, 0); float wander = .12f; };

// Grows a limb until it leaves the outline, forks it, and goes on with both halves.
static void limb(std::vector<Node>& N, Rng& g, const Species& S, int from, Vec3 dir, float len, int depth, const Fork& F, int id, int hand) {
    int cur = from; float s = 0; const Vec3 w(g.r(0, 99), g.r(0, 99), g.r(0, 99)); const float step = S.step;
    while (s < len) {
        dir = normalize(dir + F.pull * step + Vec3(noise3(w + Vec3(s * 1.1f, 0, 0)), noise3(w + Vec3(0, s * 1.1f, 7)) * .6f, noise3(w + Vec3(5, 3, s * 1.1f))) * F.wander);
        const Vec3 p = N[cur].p + dir * step; if (p.y > S.clear + .6f && S.env(p, 0) < .06f) return;
        cur = addNode(N, cur, p, id, true); s += step;
    }
    if (depth <= 0) return;
    const Vec3 d = N[cur].d; Vec3 level = cross(Vec3(0, 1, 0), d); level = normalizeSafe(level, perp(d)); const Vec3 other = cross(d, level);
    const float roll = (1 - F.flat) * g.r(-1.4f, 1.4f); const Vec3 side = normalize(level * std::cos(roll) + other * std::sin(roll)) * (hand ? 1.f : -1.f);
    limb(N, g, S, cur, bentAway(d, side * -1.f, F.straight * g.r(.6f, 1.3f)), len * F.keep * g.r(.88f, 1.12f), depth - 1, F, id * 3 + 1, !hand);
    limb(N, g, S, cur, bentAway(d, side, F.away * g.r(.8f, 1.2f)), len * F.side * g.r(.85f, 1.15f), depth - 1, F, id * 3 + 2, hand);
}
// The stem up to `top`, leaning and winding a little; returns its nodes.
static std::vector<int> stemUp(std::vector<Node>& N, Rng& g, const Species& S, float top, float lean, float wind, float up) {
    int c = addNode(N, -1, Vec3(0, 0, 0), 0, true); std::vector<int> tr = { c }; Vec3 d = normalize(Vec3(g.r(-lean, lean), 1, g.r(-lean, lean))); const Vec3 w(g.r(0, 99), g.r(0, 99), 0);
    while (N[c].p.y < top) { const float y = N[c].p.y; d = normalize(d + Vec3(noise3(w + Vec3(y * .8f, 0, 0)), up, noise3(w + Vec3(0, y * .8f, 9))) * wind); c = addNode(N, c, N[c].p + d * S.step, 0, true); tr.push_back(c); }
    return tr;
}
static int nodeAt(const std::vector<Node>& N, const std::vector<int>& tr, float h) { int at = tr[0]; for (int k : tr) if (N[k].p.y <= h) at = k; return at; }

// An outline turned about the stem: its radius by height, pushed in and out by a slow wave
// of its own, so that no crown is round from below.
static std::function<float(const Vec3&, float)> outline(uint32_t v, float y0, float y1, float uneven, std::function<float(float)> R) {
    return [=](const Vec3& p, float n) {
        if (p.y < y0 || p.y > y1) return -1.f;
        const float a = std::atan2(p.z, p.x), sd = v * 1.7f; const float wave = noise3(Vec3(std::cos(a) * 1.1f + sd, std::sin(a) * 1.1f, p.y * .28f + sd)) + .5f * noise3(Vec3(std::cos(a) * 2.6f, std::sin(a) * 2.6f + sd, p.y * .6f));
        const float r = R((p.y - y0) / (y1 - y0)) * (1 + uneven * wave); return (r - std::sqrt(p.x * p.x + p.z * p.z)) / std::max(r, .35f) + .16f * n;
    };
}
static float dome(float t, float widest, float foot) { return t < widest ? mixf(foot, 1.f, std::sin(HALF_PI * t / widest)) : std::sqrt(std::max(0.f, 1 - sqr((t - widest) / (1.001f - widest)))); }

// ------------------------------------------------------------------ kinds --
static Species planeSp(uint32_t v = 0) {
    Species S; S.group = gPlane; S.name = "plane"; S.H = 11.8f; S.trunkR = .255f; S.barkSlice = bPlane; S.leafSlice = sPlane; S.clear = 3.1f;
    S.env = outline(v + 3, 3.3f, 11.9f, .34f, [](float t) { return 4.35f * dome(t, .42f, .50f); });
    S.boxLo = Vec3(-5.6f, 3.3f, -5.6f); S.boxHi = Vec3(5.6f, 11.9f, 5.6f); S.attract = 1750; S.step = .23f; S.infl = 2.0f; S.kill = .40f; S.tropism = Vec3(0, -.10f, 0); S.gnarl = .15f;
    S.clumps = 52; S.clumpR = 1.12f; S.clumpFlat = .62f; S.clumpGap = 1.50f; S.loose = .08f;
    S.cardLen = .84f; S.cardAspect = .5f; S.perTip = 2.1f; S.perSide = .70f; S.upBias = .60f; S.rndBias = .75f; S.droop = .30f; S.leafR = .012f; S.shell = .55f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species& S) {
        std::vector<int> tr = stemUp(N, g, S, g.r(4.9f, 5.7f), .07f, .16f, .35f); float az = g.r(0, 6.28f); int id = 1;
        Fork f; f.pull = Vec3(0, .13f, 0); f.wander = .13f; f.flat = .55f;
        for (float h = 3.0f; h < N[tr.back()].p.y - .4f; h += g.r(.42f, .72f)) { az += 2.39996f + g.r(-.4f, .4f); const float t = (h - 3.0f) / 2.6f; limb(N, g, S, nodeAt(N, tr, h), heading(az, mixf(.40f, .75f, t) + g.r(-.10f, .10f)), g.r(1.25f, 1.7f), 3, f, id++, id & 1); }
        // the leader does not go to the top, it splits
        const int n = 2 + (int)(g.f() * 1.99f); const float a0 = g.r(0, 6.28f); f.keep = .84f;
        for (int k = 0; k < n; ++k) limb(N, g, S, tr.back(), heading(a0 + k * 2 * kPi / n + g.r(-.3f, .3f), g.r(1.02f, 1.24f)), g.r(1.6f, 2.0f), 3, f, id++, k & 1);
    };
    return S;
}
static Species elmSp(uint32_t v = 0) {
    Species S; S.group = gElm; S.name = "elm"; S.H = 12.6f; S.trunkR = .27f; S.barkSlice = bElm; S.leafSlice = sElm; S.clear = 3.2f;
    S.env = outline(v + 11, 3.9f, 12.8f, .26f, [](float t) { return t < .66f ? mixf(1.15f, 4.5f, std::pow(t / .66f, .95f)) : 4.5f * std::sqrt(std::max(0.f, 1 - sqr((t - .66f) / .345f))); });
    S.boxLo = Vec3(-5.6f, 3.9f, -5.6f); S.boxHi = Vec3(5.6f, 12.8f, 5.6f); S.attract = 2300; S.step = .23f; S.infl = 2.0f; S.kill = .37f; S.tropism = Vec3(0, -.34f, 0); S.gnarl = .13f;
    S.clumps = 60; S.clumpR = 1.10f; S.clumpFlat = .62f; S.clumpGap = 1.38f; S.loose = .10f;
    S.cardLen = .80f; S.cardAspect = .5f; S.perTip = 2.1f; S.perSide = .72f; S.upBias = .65f; S.rndBias = .70f; S.droop = .50f; S.leafR = .012f; S.shell = .50f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species& S) {
        std::vector<int> tr = stemUp(N, g, S, 3.15f, .05f, .08f, .5f); float az = g.r(0, 6.28f); const int n = 5 + (int)(g.f() * 1.99f);
        Fork f; f.keep = .86f; f.side = .72f; f.straight = .17f; f.away = .46f; f.flat = .75f; f.wander = .09f; f.pull = Vec3(0, .02f, 0);
        for (int k = 0; k < n; ++k) { az += 2 * kPi / n + g.r(-.25f, .25f); limb(N, g, S, nodeAt(N, tr, k < 2 ? 2.75f : 3.2f), heading(az, g.r(1.02f, 1.26f)), g.r(1.7f, 2.3f), 3, f, k + 1, k & 1); }
    };
    return S;
}
static Species locustSp(uint32_t v = 0) {
    Species S; S.group = gLocust; S.name = "locust"; S.H = 10.3f; S.trunkR = .185f; S.barkSlice = bLocust; S.leafSlice = sLocust; S.clear = 3.0f;
    S.env = outline(v + 23, 3.7f, 10.5f, .50f, [](float t) { return 4.5f * dome(t, .52f, .42f); });
    S.boxLo = Vec3(-6.f, 3.7f, -6.f); S.boxHi = Vec3(6.f, 10.5f, 6.f); S.attract = 1500; S.step = .24f; S.infl = 2.2f; S.kill = .45f; S.tropism = Vec3(0, -.05f, 0); S.gnarl = .24f;
    S.clumps = 34; S.clumpR = 1.30f; S.clumpFlat = .33f; S.clumpGap = 1.70f; S.loose = .10f;
    S.cardLen = .78f; S.cardAspect = .5f; S.perTip = 2.3f; S.perSide = .80f; S.upBias = .95f; S.rndBias = .65f; S.droop = .20f; S.leafR = .012f; S.shell = .30f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species& S) {
        std::vector<int> tr = stemUp(N, g, S, g.r(3.7f, 4.5f), .06f, .15f, .30f); float az = g.r(0, 6.28f); int id = 1;
        Fork f; f.keep = .82f; f.side = .70f; f.straight = .38f; f.away = .80f; f.flat = .80f; f.wander = .20f; f.pull = Vec3(0, -.01f, 0);
        for (float h = 2.9f; h < N[tr.back()].p.y - .2f; h += g.r(.38f, .62f)) { az += 2.39996f + g.r(-.35f, .35f); limb(N, g, S, nodeAt(N, tr, h), heading(az, g.r(.42f, .72f)), g.r(1.4f, 1.9f), 3, f, id++, id & 1); }
        const float a0 = g.r(0, 6.28f); for (int k = 0; k < 3; ++k) limb(N, g, S, tr.back(), heading(a0 + k * 2.09f + g.r(-.35f, .35f), g.r(.80f, 1.12f)), g.r(1.5f, 2.0f), 3, f, id++, k & 1);
    };
    return S;
}
static Species oakSp(uint32_t v = 0) {
    Species S; S.group = gOak; S.name = "oak"; S.H = 12.9f; S.trunkR = .235f; S.barkSlice = bElm; S.leafSlice = sOak; S.clear = 2.5f;
    S.env = outline(v + 37, 2.55f, 13.1f, .24f, [](float t) { return 3.95f * (t < .20f ? mixf(.72f, 1.f, t / .20f) : std::pow(1 - (t - .20f) / .80f, .72f)) + .10f; });
    S.boxLo = Vec3(-5.f, 2.55f, -5.f); S.boxHi = Vec3(5.f, 13.1f, 5.f); S.attract = 2300; S.step = .22f; S.infl = 1.8f; S.kill = .35f; S.tropism = Vec3(0, -.04f, 0); S.gnarl = .13f;
    S.clumps = 66; S.clumpR = 1.0f; S.clumpFlat = .55f; S.clumpGap = 1.25f; S.loose = .10f;
    S.cardLen = .78f; S.cardAspect = .5f; S.perTip = 2.1f; S.perSide = .74f; S.upBias = .70f; S.rndBias = .70f; S.droop = .18f; S.leafR = .012f; S.shell = .45f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species& S) {
        std::vector<int> tr = stemUp(N, g, S, 12.0f, .025f, .05f, .9f); float az = g.r(0, 6.28f); int id = 1;
        for (float h = 2.85f; h < 11.4f; h += mixf(.30f, .48f, saturate((h - 3) / 7)) * g.r(.8f, 1.25f)) {
            az += 2.39996f + g.r(-.35f, .35f); const float t = saturate((h - 2.85f) / 8.4f); Fork f; f.keep = .74f; f.side = .58f; f.straight = .16f; f.away = .74f; f.flat = .90f; f.wander = .08f; f.pull = Vec3(0, mixf(-.05f, .10f, t), 0);
            limb(N, g, S, nodeAt(N, tr, h), heading(az, mixf(.02f, .80f, std::pow(t, .8f)) + g.r(-.08f, .08f)), mixf(1.75f, .70f, t) * g.r(.88f, 1.12f), t > .75f ? 1 : 2, f, id++, id & 1);
        }
    };
    return S;
}
static Species pearSp(uint32_t v = 0) {
    Species S; S.group = gPear; S.name = "pear"; S.H = 9.4f; S.trunkR = .165f; S.barkSlice = bLocust; S.leafSlice = sPear; S.clear = 2.3f;
    S.env = outline(v + 51, 2.6f, 9.6f, .20f, [](float t) { return 2.45f * dome(t, .36f, .55f) + .05f; });
    S.boxLo = Vec3(-3.1f, 2.6f, -3.1f); S.boxHi = Vec3(3.1f, 9.6f, 3.1f); S.attract = 1500; S.step = .19f; S.infl = 1.5f; S.kill = .31f; S.tropism = Vec3(0, .10f, 0); S.gnarl = .12f;
    S.clumps = 44; S.clumpR = .76f; S.clumpFlat = .85f; S.clumpGap = 1.02f; S.loose = .12f;
    S.cardLen = .66f; S.cardAspect = .5f; S.perTip = 2.2f; S.perSide = .78f; S.upBias = .50f; S.rndBias = .80f; S.droop = .02f; S.leafR = .011f; S.shell = .45f;
    S.scaffold = [](std::vector<Node>& N, Rng& g, const Species& S) {
        std::vector<int> tr = stemUp(N, g, S, 5.4f, .04f, .08f, .6f); float az = g.r(0, 6.28f); int id = 1;
        Fork f; f.keep = .84f; f.side = .68f; f.straight = .16f; f.away = .44f; f.flat = .45f; f.wander = .08f; f.pull = Vec3(0, .16f, 0);
        for (float h = 2.25f; h < 5.2f; h += g.r(.20f, .36f)) { az += 2.39996f + g.r(-.3f, .3f); const float t = (h - 2.25f) / 3.f; limb(N, g, S, nodeAt(N, tr, h), heading(az, mixf(.78f, 1.10f, t) + g.r(-.08f, .08f)), mixf(1.3f, 1.0f, t) * g.r(.9f, 1.1f), 3, f, id++, id & 1); }
        limb(N, g, S, tr.back(), heading(az, 1.45f), 1.3f, 3, f, id, 0);
    };
    return S;
}
