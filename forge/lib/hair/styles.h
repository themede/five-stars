// styles.h - the hairstyles, brows, lashes and beards themselves, as directions for grow.h.
// Everything is measured from the marks of the head (head.h), so a style can be grown again
// on any head. To add one: write a function, name it in styleList(). docs/anatomy/HAIR.md.
#pragma once
#include "grow.h"

namespace hair {

struct StyleName { const char* id; char who; const char* what; };       // who: m, w, or b for both
inline const std::vector<StyleName>& styleList() {
    static const std::vector<StyleName> l = {
        { "crop", 'm', "short and textured, faded sides" }, { "quiff", 'm', "side parting, front swept up" }, { "buzz", 'm', "clippers all over" },
        { "swept", 'm', "medium, swept back to the nape" }, { "curls", 'm', "short curls, tight sides" },
        { "bob", 'w', "layered, to the chin, side parting" }, { "waves", 'w', "long and wavy" }, { "ponytail", 'w', "tied high at the back" },
        { "pixie", 'w', "short, fringe to one side" }, { "ringlets", 'w', "curls to the shoulders" },
        { "brows", 'b', "" }, { "lashes", 'b', "" }, { "stubble", 'm', "three days" }, { "beard", 'm', "short and full" }, { "moustache", 'm', "" } };
    return l;
}
inline float n01(const Vec3& p) { return saturate(.5f + .75f*noise(p)); }       // noise as a share
inline float ramp(float a, float b, float x) { return smoothstep01((x - a)/(b - a)); }

// The parts of a head a hairdresser speaks of.
struct Place {
    Marks m; Vec3 crown; float mid;
    explicit Place(const Head& h) : m(h.m), crown(h.woman ? -.006f : .010f, h.m.vertex.y, h.m.ear.z - .046f), mid(h.m.eye.y + .012f) {}
    // Degrees above the side of the head: 0 over the ear, 90 on top. The front hair line counts as top.
    float rise(const Vec3& p) const { return std::atan2(p.y - mid, std::sqrt(p.x*p.x + sq(std::min(0.f, p.z - m.ear.z - .01f)*.80f)))*RAD2DEG; }
    float ahead(const Vec3& p) const { return ramp(m.ear.z - .02f, m.ear.z + .075f, p.z); }           // 0 behind the ears, 1 at the forehead
    Vec3 round(const Vec3& q, float down = -.25f) const { return unit(Vec3(q.x - crown.x, down, q.z - crown.z), Vec3(0,0,-1)); }      // away from the crown
    Vec3 whorl(const Vec3& q) const { const float x = q.x - crown.x, z = q.z - crown.z, r = std::sqrt(x*x + z*z), k = saturate(1 - r/.022f); return unit(Vec3(z, 0, -x), Vec3(1,0,0))*(1.0f*k); }
};
inline Vec3 stir(const Vec3& p, float scale, float amount) { return Vec3(n01(p*scale) - .5f, n01(p*scale + Vec3(17,5,9)) - .5f, n01(p*scale + Vec3(3,29,13)) - .5f)*(2*amount); }

inline Style common(const Head&, const char* name, float edge = .007f) {
    Style s; s.name = name; s.soft = edge;
    s.grows = [edge](const Root& r) { return r.line <= 0 ? 0.f : .10f + .90f*saturate(r.line/edge); };
    return s;
}

// ---------------------------------------------------------------------- men ---
inline Style crop(const Head& h) {
    const Place P(h); Style s = common(h, "crop", .009f); s.guides = 2600; s.hairs = 62000; s.points = 13; s.width = .95f;
    s.length = [P](const Root& r) { const float t = ramp(38, 60, P.rise(r.p)), side = lerpf(.0035f, .013f, ramp(.0f, .045f, r.line)); return lerpf(side, lerpf(.034f, .050f, P.ahead(r.p)), t)*(.85f + .3f*n01(r.p*70.f)); };
    s.flow = [P](const Vec3& q, const Root& r, float) { const float t = ramp(36, 58, P.rise(r.p)); return lerp(Vec3(0, -1, -.30f), unit(P.round(q)*.55f + Vec3(.40f, .1f, .95f)) + P.whorl(q) + stir(r.p, 62.f, .75f), t); };
    s.height = [P](const Root& r, float s_, float len) { const float t = ramp(36, 58, P.rise(r.p)), front = ramp(.034f, .006f, r.line)*P.ahead(r.p); return s_*lerpf(.42f, .40f + .30f*front, t) + .002f*std::sin(s_/std::max(.004f, len)*3.1f); };
    s.firm = [](const Root&) { return 1.f; }; s.stand = 1.1f; s.turn = .34f; s.lockSize = .0085f; s.lock = .80f; s.uneven = .28f; s.wave = .0012f; s.waveLong = .035f; s.keep0 = .30f; s.keep1 = .95f; s.wild = .05f; return s;
}
inline Style quiff(const Head& h) {
    const Place P(h); const float part = P.m.side*.50f; Style s = common(h, "quiff", .008f); s.guides = 2400; s.hairs = 62000; s.points = 17;
    s.length = [P, part](const Root& r) { float t = ramp(36, 56, P.rise(r.p)), side = lerpf(.006f, .022f, ramp(0, .045f, r.line)); if (r.p.x > part && r.p.z > P.crown.z + .01f) t = std::min(t, .22f); return lerpf(side, lerpf(.055f, .088f, P.ahead(r.p)), t)*(.90f + .20f*n01(r.p*60.f)); };
    s.side = [P, part](const Root& r) { return r.p.z > P.crown.z + .01f && r.p.x > part ? 1 : 0; };
    s.flow = [P, part](const Vec3& q, const Root& r, float s_) {
        const float t = ramp(36, 56, P.rise(r.p)), a = P.ahead(r.p); if (r.p.x > part && r.p.z > P.crown.z + .01f) return Vec3(.25f, -1, -.55f);       // the short side of the parting
        const Vec3 up = unit(Vec3(-.42f, .55f, .05f)), over = unit(Vec3(-.72f, -.02f, -.78f)); const Vec3 top = lerp(P.round(q)*1.f + Vec3(-.7f, 0, -.35f), lerp(up, over, ramp(.008f, .045f, s_)), a) + P.whorl(q)*.8f + stir(r.p, 45.f, .22f);
        return lerp(Vec3(0, -1, -.40f), top, t); };
    s.height = [P](const Root& r, float s_, float len) { const float t = ramp(36, 56, P.rise(r.p)), x = s_/len, f = ramp(.050f, .004f, r.line)*P.ahead(r.p); return lerpf(s_*.35f, (.005f + .021f*f)*std::sin(std::min(1.f, x*1.9f)*1.57f) + .004f*f, t); };
    s.firm = [](const Root& r) { (void)r; return .110f; }; s.stand = 1.2f; s.turn = .36f; s.lockSize = .012f; s.lock = .55f; s.uneven = .14f; s.wave = .0016f; s.waveLong = .06f; s.keep0 = .25f; s.keep1 = .85f; s.wild = .03f; return s;
}
inline Style buzz(const Head& h) {
    const Place P(h); Style s = common(h, "buzz", .010f); s.guides = 2400; s.hairs = 90000; s.points = 5; s.width = .62f;
    s.length = [P](const Root& r) { return lerpf(.0030f, .0072f, ramp(10, 50, P.rise(r.p)))*(.9f + .2f*n01(r.p*90.f)); };
    s.flow = [P](const Vec3& q, const Root& r, float) { return lerp(Vec3(0, -1, -.25f), P.round(q) + P.whorl(q)*1.5f + Vec3(0, 0, .6f)*P.ahead(q), ramp(30, 60, P.rise(r.p))); };
    s.height = [](const Root&, float s_, float) { return s_*.72f; }; s.firm = [](const Root&) { return 1.f; }; s.stand = 1.6f; s.turn = .25f; s.lockSize = .006f; s.lock = .10f; s.uneven = .06f; s.wave = 0; s.keep0 = 0; s.keep1 = .2f; s.wild = .02f; return s;
}
inline Style swept(const Head& h) {
    const Place P(h); const float nape = P.m.chin.y + .006f; Style s = common(h, "swept", .008f); s.guides = 1900; s.hairs = 56000; s.points = 23;
    s.length = [P](const Root& r) { return lerpf(.075f, .185f, ramp(5, 60, P.rise(r.p))); };
    s.flow = [P](const Vec3& q, const Root& r, float s_) {
        const float a = P.ahead(q), sg = q.x > 0 ? 1.f : -1.f, side = r.p.x > .012f ? 1.f : -1.f; Vec3 d = lerp(Vec3(sg*.05f, -1, -.12f), Vec3(side*.22f, -.10f, -1), std::max(a, ramp(35, 60, P.rise(q))*ramp(P.crown.z - .025f, P.crown.z + .03f, q.z)));
        if (std::fabs(q.x) > P.m.side - .012f && q.y < P.m.eye.y + .045f && q.z > P.m.ear.z - .03f) d = Vec3(sg*.12f, -.18f, -1);          // over the ears and behind them
        if (s_ < .03f && P.ahead(r.p) > .5f) d = d + Vec3(0, .55f*(1 - s_/.03f), 0); return d + stir(r.p, 38.f, .16f); };
    s.height = [P](const Root& r, float s_, float) { const float f = ramp(.045f, .004f, r.line)*P.ahead(r.p), top = ramp(10, 60, P.rise(r.p)); return .003f + .009f*top + .013f*f*std::sin(std::min(1.f, s_/.06f)*3.1f*.75f); };
    s.cut = [P, nape](const Vec3& q, const Root& r, float) { return q.y < nape + .034f*ramp(10, 60, P.rise(r.p))*n01(r.p*50.f) + .018f*n01(r.p*95.f); };
    s.firm = [P](const Root& r) { return .05f + .05f*P.ahead(r.p); }; s.stand = 1.f; s.turn = .32f; s.lockSize = .015f; s.lock = .55f; s.uneven = .16f; s.wave = .003f; s.waveLong = .085f; s.curl = .0024f; s.curlLong = .085f; s.apart = .3f; s.feather = .24f; s.keep0 = .30f; s.keep1 = .88f; s.wild = .035f; return s;
}
inline Style curls(const Head& h) {
    const Place P(h); Style s = common(h, "curls", .009f); s.guides = 2200; s.hairs = 56000; s.points = 25; s.width = .95f;
    s.length = [P](const Root& r) { return lerpf(lerpf(.004f, .014f, ramp(0, .04f, r.line)), .072f, ramp(34, 58, P.rise(r.p)))*(.8f + .4f*n01(r.p*55.f)); };
    s.flow = [P](const Vec3& q, const Root& r, float) { return lerp(Vec3(0, -1, -.2f), P.round(q, -.1f)*.8f + Vec3(.2f, .15f, .6f)*P.ahead(r.p) + stir(r.p, 70.f, 1.0f), ramp(34, 56, P.rise(r.p))); };
    s.height = [P](const Root& r, float s_, float) { return lerpf(s_*.4f, std::min(.030f, s_*.62f), ramp(34, 56, P.rise(r.p))); };
    s.firm = [](const Root&) { return .05f; }; s.stand = 1.5f; s.turn = .22f; s.lockSize = .0105f; s.lock = .85f; s.uneven = .22f; s.wave = .004f; s.waveLong = .03f; s.curl = .0044f; s.curlLong = .021f; s.keep0 = .55f; s.keep1 = .97f; s.wild = .05f; return s;
}

// -------------------------------------------------------------------- women ---
// Falls to both sides of a parting and past the face.
inline Vec3 parted(const Place& P, const Vec3& q, const Root& r, float part, float back) {
    const float side = r.p.x >= part ? 1.f : -1.f, ahead = ramp(P.crown.z - .012f, P.crown.z + .035f, r.p.z), ax = std::fabs(q.x), sg = q.x > 0 ? 1.f : -1.f;
    Vec3 d = unit(lerp(P.round(q), unit(Vec3(side, -.12f, -back)), ahead)); const float line = saturate(1 - std::fabs(q.x - part)/.018f)*ahead;
    if (q.y > P.m.vertex.y - .05f) d = unit(d*(1 - .45f*line) + Vec3(0, .2f, -.75f)*line + P.whorl(q)*(1 - ahead));
    { const float x = q.x - P.crown.x, z = q.z - P.crown.z, k = saturate(1.2f - std::sqrt(x*x + z*z)/.022f); if (k > 0) d = unit(d + stir(r.p, 160.f, 1.5f)*k + Vec3(0, .5f*k, -.6f*k)); }
    // Before the face it goes on round the forehead; it may fall once it is past the temple.
    const float face = ramp(P.m.ear.z + .012f, P.m.ear.z + .042f, q.z)*ramp(P.m.side + .010f, P.m.side - .006f, ax);
    d = unit(d + Vec3(0, -1.6f*ramp(P.m.vertex.y - .008f, P.m.vertex.y - .045f, q.y)*(1 - face), 0)); d = unit(lerp(d, unit(Vec3(side, .05f - .35f*saturate((P.m.vertex.y - .03f - q.y)/.04f), -.62f)), face));
    if (q.z > P.m.ear.z + .020f && q.y < P.m.eye.y + .055f) d = unit(d + Vec3(sg*(ax < P.m.side ? .9f : .10f), 0, -.9f)*saturate((q.z - P.m.ear.z - .020f)/.025f));
    return d;
}
inline Style bob(const Head& h) {
    const Place P(h); const float part = P.m.side*.34f, end = P.m.chin.y + .012f; Style s = common(h, "bob"); s.guides = 1700; s.hairs = 60000; s.points = 25;
    s.length = [](const Root&) { return .36f; }; s.side = [P, part](const Root& r) { return r.p.z > P.crown.z + .020f ? (r.p.x >= part ? 1 : 2) : 0; };
    s.flow = [P, part, end](const Vec3& q, const Root& r, float) { Vec3 d = parted(P, q, r, part, .30f); const float low = ramp(end + .055f, end, q.y); return d + Vec3(-q.x, 0, -(q.z - P.m.ear.z + .01f))*(low*6.f) + stir(r.p, 30.f, .12f); };
    s.height = [P](const Root& r, float s_, float) { const float top = ramp(-10, 65, P.rise(r.p)); return .004f + .021f*top*std::sin(std::min(1.f, s_/.10f)*1.57f); };
    s.cut = [P, end](const Vec3& q, const Root& r, float) { const float top = ramp(0, 70, P.rise(r.p)), f = ramp(P.m.ear.z, P.m.ear.z + .05f, q.z); return q.y < end + .042f*top*n01(r.p*48.f) + .014f*top + .016f*n01(r.p*95.f) + .004f*f; };
    s.firm = [](const Root&) { return .035f; }; s.stand = .9f; s.turn = .26f; s.lockSize = .017f; s.lock = .55f; s.uneven = .06f; s.wave = .0030f; s.waveLong = .098f; s.curl = .0045f; s.curlLong = .088f; s.apart = .22f; s.feather = .18f; s.keep0 = .35f; s.keep1 = .88f; s.wild = .035f; return s;
}
inline Style waves(const Head& h) {
    const Place P(h); const float part = P.m.side*.14f, end = P.m.chin.y - .175f; Style s = common(h, "waves"); s.guides = 1700; s.hairs = 36000; s.points = 41; s.width = 1.39f;
    s.length = [](const Root&) { return .62f; }; s.side = [P, part](const Root& r) { return r.p.z > P.crown.z + .020f ? (r.p.x >= part ? 1 : 2) : 0; };
    s.flow = [P, part](const Vec3& q, const Root& r, float) { Vec3 d = parted(P, q, r, part, .35f); const float sg = r.p.x > 0 ? 1.f : -1.f; if (q.y < P.m.ear.y) d = unit(Vec3(sg*.10f, -1, q.z > P.m.ear.z - .02f ? -.30f : -.04f)); return d + stir(r.p, 24.f, .12f); };
    s.height = [P](const Root& r, float s_, float) { const float top = ramp(-10, 65, P.rise(r.p)); return .005f + .018f*top*std::sin(std::min(1.f, s_/.10f)*1.57f); };
    s.cut = [P, end](const Vec3& q, const Root& r, float) { const float top = ramp(0, 70, P.rise(r.p)); return q.y < end + .10f*top*n01(r.p*40.f) + .02f*n01(r.p*90.f); };
    s.firm = [](const Root&) { return .035f; }; s.stand = .9f; s.turn = .24f; s.lockSize = .020f; s.lock = .62f; s.uneven = .06f; s.wave = .0040f; s.waveLong = .105f; s.curl = .0085f; s.curlLong = .098f; s.apart = .22f; s.feather = .20f; s.keep0 = .45f; s.keep1 = .90f; s.wild = .035f; return s;
}
// Where a ponytail is tied: on the back of the head, a little above the eyes.
inline Vec3 tieOf(const Head& h) { float back = 0; for (const Vec3& p : h.skin.p) if (std::fabs(p.x) < .02f && std::fabs(p.y - h.m.eye.y - .045f) < .01f) back = std::min(back, p.z); return Vec3(0, h.m.eye.y + .052f, back - .010f); }
// The hair of the skull, drawn into the band; what comes out of it grows separately (tail()).
inline Style ponytail(const Head& h) {
    const Place P(h); Style s = common(h, "ponytail", .010f); s.guides = 1700; s.hairs = 42000; s.points = 33; const Vec3 tie = tieOf(h);
    s.length = [](const Root&) { return .2f; }; s.flow = [](const Vec3&, const Root&, float) { return Vec3(0,-1,0); }; s.height = [](const Root&, float, float) { return .003f; };
    s.path = [P, tie](const Root& r, const HairSolid& head, const Vec3& H, float, std::vector<Vec3>& w) {
        const float a = std::atan2(r.p.y - tie.y, r.p.x), b = std::sqrt(n01(r.p*83.f + Vec3(4,4,4))); const Vec3 seat = tie + Vec3(std::cos(a), std::sin(a), 0)*(.0095f*b);
        const float span = length(seat - r.p), loose = .0025f + .0050f*ramp(20, 70, P.rise(r.p)) + .0018f*n01(r.p*60.f); const int n = std::max(6, (int)(span/.005f));
        for (int i = 0; i <= n; ++i) { const float t = (float)i/n; Vec3 p = lerp(r.p, seat, t) - H; for (int k = 0; k < 4; ++k) { const float want = lerpf(std::min(.0012f + t*.03f, loose), .006f, ramp(.75f, 1, t)), d = head.at(p); if (d < want) p = p + head.out(p)*(want - d); } w.push_back(p); }
        w.push_back(w.back() + Vec3(0, .002f, -.006f)); return 1.f; };
    s.stand = .1f; s.lockSize = .013f; s.lock = .15f; s.uneven = 0; s.wave = 0; s.keep0 = .10f; s.keep1 = .55f; s.wild = .012f; s.feather = 0; return s;
}
// A bundle that starts at a band, and the lock that is wound round the band.
inline HairAsset tail(const Head& h, float length_, float thick, uint32_t seed) {
    HairAsset a; Dice dice(seed); const int N = kHairPoints; const Vec3 tie = tieOf(h) + Vec3(0, .001f, -.002f), H = h.skin.head; std::vector<Vec3> at; std::vector<int> wound;
    auto guide = [&](const std::vector<Vec3>& w, float hold_, float phase) { float seg = 0; for (int i = 1; i < N; ++i) seg += length(w[i] - w[i-1])/(N-1); Vec3 p = w[0]; for (int i = 0; i < N; ++i) { HairF4 q; q.x = p.x; q.y = p.y; q.z = p.z; q.w = .0015f; a.rest.push_back(q); const Vec3 d = i + 1 < N ? unit(w[i+1] - w[i]) : Vec3(0,-1,0); q.x = d.x; q.y = d.y; q.z = d.z; q.w = .7f; a.aim.push_back(q); p = p + d*seg; } a.seg.push_back(seg); a.phase.push_back(phase); a.hold.push_back(hold_); at.push_back(w[0]); };
    for (int g = 0; g < 240; ++g) { const float b = std::sqrt((g + .5f)/240), t0 = g*2.39996f; const Vec3 off(std::cos(t0)*b, std::sin(t0)*b, 0); const float len = length_*(1 - .20f*n01(off*3.f) - .10f*dice()), step = len/(N-1); Vec3 p = tie + off*thick - H, dir = unit(Vec3(off.x*.25f, .22f + off.y*.25f, -1)); std::vector<Vec3> w(1, p);
        for (int i = 1; i < N; ++i) { const float t = (float)i/(N-1); dir = unit(lerp(dir, Vec3(0, -1, .04f), 1 - std::pow(.80f, step/.012f))); const float swell = .75f*std::sin(std::min(1.f, t*1.25f)*2.6f) - .35f*t; p = p + dir*step; w.push_back(p + Vec3(off.x, 0, off.y)*(thick*swell)); }
        guide(w, 1.3f, 2.2f*n01(off*2.f + Vec3(5,5,5))); }
    for (int g = 0; g < 60; ++g) { const float z = ((g + .5f)/60 - .5f)*.011f, t0 = 4.7f + g*.02f; std::vector<Vec3> w; for (int i = 0; i < N; ++i) { const float t = (float)i/(N-1); w.push_back(tie + Vec3(std::cos(t0 + t*5.9f), std::sin(t0 + t*5.9f), 0)*(thick*1.10f + .0012f*std::cos(z/.011f*3.1f)) + Vec3(0, z*.25f, -.002f + z) - H); } guide(w, 17, 0); }
    const int tails = 240; auto hairs = [&](int n, int g0, int g1, bool coil) { for (int k = 0; k < n; ++k) { HairStrand s; Vec3 p; if (coil) { const int g = g0 + (int)(dice()*(g1 - g0)); p = at[g] + Vec3(dice.in(-.0006f,.0006f), dice.in(-.0006f,.0006f), dice.in(-.0004f,.0004f)); } else { const float b = std::sqrt(dice()), t = dice()*6.2832f; p = tie + Vec3(std::cos(t), std::sin(t), 0)*(b*thick) - H; }
            int best[3] = { g0, g0, g0 }; float bd[3] = { 9, 9, 9 }; for (int g = g0; g < g1; ++g) { const float d = lengthSq(at[g] - p); if (d >= bd[2]) continue; const int m = d < bd[0] ? 0 : d < bd[1] ? 1 : 2; for (int e = 2; e > m; --e) { best[e] = best[e-1]; bd[e] = bd[e-1]; } best[m] = g; bd[m] = d; }
            float w[3], t = 0; for (int e = 0; e < 3; ++e) { w[e] = 1/(std::sqrt(bd[e]) + .0005f); t += w[e]; s.guide[e] = (uint16_t)best[e]; } s.share[0] = (uint16_t)(w[0]/t*65535); s.share[1] = (uint16_t)(w[1]/t*65535);
            s.root[0] = p.x; s.root[1] = p.y; s.root[2] = p.z; s.seed = (uint16_t)(dice.g() & 0xffff); const float f = dice(); s.length = (uint8_t)(255*(coil ? 1 : 1 - .30f*f*f)); s.keep = (uint8_t)(255*(coil ? .1f : dice.in(.05f, .55f))); s.tint = (uint8_t)(coil ? 96 + 40*dice() : 90 + 76*dice()); s.stray = (uint8_t)(255*(coil ? .02f : dice() < .03f ? .7f : .22f*dice())); a.strand.push_back(s); } };
    hairs(17500, 0, tails, false); hairs(2600, tails, (int)at.size(), true); a.by.assign(a.rest.size()*2, ~0u); return a;
}
// Two pieces grown apart worn as one.
inline void join(HairAsset& a, const HairAsset& b, uint32_t seed) {
    const uint32_t g = (uint32_t)a.guides(), p = g*kHairPoints; a.rest.insert(a.rest.end(), b.rest.begin(), b.rest.end()); a.aim.insert(a.aim.end(), b.aim.begin(), b.aim.end()); a.seg.insert(a.seg.end(), b.seg.begin(), b.seg.end()); a.phase.insert(a.phase.end(), b.phase.begin(), b.phase.end()); a.hold.insert(a.hold.end(), b.hold.begin(), b.hold.end());
    for (uint32_t o : b.by) a.by.push_back(o == ~0u ? o : o + p); for (HairStrand s : b.strand) { for (uint16_t& k : s.guide) k = (uint16_t)(k + g); a.strand.push_back(s); } std::mt19937 r(seed); std::shuffle(a.strand.begin(), a.strand.end(), r);
}
inline Style pixie(const Head& h) {
    const Place P(h); const float part = P.m.side*.45f; Style s = common(h, "pixie", .008f); s.guides = 2200; s.hairs = 60000; s.points = 17;
    s.length = [P](const Root& r) { const float t = ramp(20, 58, P.rise(r.p)); return lerpf(lerpf(.020f, .040f, ramp(0, .04f, r.line)), lerpf(.060f, .090f, P.ahead(r.p)), t)*(.86f + .28f*n01(r.p*58.f)); };
    s.side = [P, part](const Root& r) { return r.p.z > P.crown.z + .012f && r.p.x > part ? 1 : 0; };
    s.flow = [P, part](const Vec3& q, const Root& r, float) { const float a = P.ahead(r.p), t = ramp(25, 55, P.rise(r.p)); if (r.p.x > part && r.p.z > P.crown.z + .012f) return Vec3(.45f, -1, .10f) + stir(r.p, 50.f, .3f);
        const Vec3 fringe = unit(Vec3(-1, -.22f, .20f)), top = lerp(P.round(q), fringe, a) + P.whorl(q); const float sg = q.x > 0 ? 1.f : -1.f; const Vec3 low = Vec3(sg*.05f, -1, q.z > P.m.ear.z ? .25f : -.05f); return lerp(low, top, std::min(t, ramp(P.m.eye.y + .030f, P.m.eye.y + .060f, q.y))) + stir(r.p, 50.f, .30f); };
    s.height = [P](const Root& r, float s_, float len) { const float t = ramp(20, 60, P.rise(r.p)); return lerpf(s_*.22f, .0035f + .0135f*std::sin(std::min(1.f, s_/len*1.6f)*1.57f), t); };
    s.firm = [](const Root&) { return .055f; }; s.stand = 1.f; s.turn = .36f; s.lockSize = .0105f; s.lock = .72f; s.uneven = .20f; s.wave = .0018f; s.waveLong = .05f; s.keep0 = .30f; s.keep1 = .93f; s.wild = .04f; return s;
}
inline Style ringlets(const Head& h) {
    const Place P(h); const float part = P.m.side*.20f, end = P.m.chin.y - .055f; Style s = common(h, "ringlets"); s.guides = 1700; s.hairs = 34000; s.points = 49; s.width = 1.32f;
    s.length = [](const Root&) { return .40f; }; s.side = [P, part](const Root& r) { return r.p.z > P.crown.z + .020f ? (r.p.x >= part ? 1 : 2) : 0; };
    s.flow = [P, part](const Vec3& q, const Root& r, float) { return parted(P, q, r, part, .25f) + stir(r.p, 40.f, .35f); };
    s.height = [P](const Root& r, float s_, float) { return .006f + .026f*ramp(-10, 60, P.rise(r.p))*std::sin(std::min(1.f, s_/.09f)*1.57f); };
    s.cut = [P, end](const Vec3& q, const Root& r, float) { const float top = ramp(0, 70, P.rise(r.p)); return q.y < end + .085f*top*n01(r.p*45.f) + .02f*n01(r.p*90.f); };
    s.firm = [](const Root&) { return .035f; }; s.stand = 1.1f; s.turn = .22f; s.lockSize = .0200f; s.lock = .94f; s.uneven = .10f; s.wave = .005f; s.waveLong = .06f; s.curl = .0078f; s.curlLong = .036f; s.keep0 = .72f; s.keep1 = .98f; s.wild = .03f; return s;
}

// --------------------------------------------------------------------- face ---
// Millimetres of the portraits, from the middle between the pupils: what the face is painted in.
struct Face { float x, y, z, side; };
inline Face faceAt(const Head& h, const Vec3& p) { return { std::fabs(p.x)/h.across, (p.y - h.m.eye.y)/h.mm, p.z/h.mm, p.x < 0 ? -1.f : 1.f }; }

inline Style brows(const Head& h) {
    Style s; s.name = "brows"; s.kind = HairKind::Brow; s.guides = 420; s.hairs = 1300; s.points = 9; s.width = h.woman ? .62f : .72f; const bool w = h.woman;
    // No brow is painted under these: they need more hair, and sit lower over an eye that is not painted narrow.
    const float low = !h.anatomical ? 0.f : w ? -.4f : 2.f, arch = w ? h.anatomical ? 4.0f : 6.2f : 4.6f; if (h.anatomical) { s.guides = 560; s.hairs = w ? 1900 : 2900; s.width = w ? .72f : .92f; }
    // Where the middle of the brow runs, and half its height. The two are not quite alike.
    auto line = [w, low, arch](const Face& f, float& half) { const float t = saturate((f.x - 10)/(w ? 52.f : 46.f)), up = f.side > 0 ? .5f : -.4f; half = w ? lerpf(3.8f, 1.2f, t*t) : lerpf(5.4f, 1.9f, t*t); const float peak = f.side > 0 ? .66f : .62f; return (w ? 8.6f : 6.4f) - low + up + arch*std::sin(std::min(1.f, t/peak)*1.57f) - (w ? 4.5f : 6.5f)*sq(std::max(0.f, (t - peak)/(1 - peak))); };
    s.grows = [&h, line](const Root& r) { const Face f = faceAt(h, r.p); if (f.z < 20 || f.x < 8.5f || f.x > (h.woman ? 63.f : 57.f) || f.y < -2 || f.y > 27) return 0.f; float half; const float mid = line(f, half), d = std::fabs(f.y - mid)/half;
        return saturate((1.15f - d)/.45f)*ramp(8.5f, 15, f.x)*ramp(h.woman ? 63.f : 57.f, h.woman ? 53.f : 48.f, f.x)*(.55f + .65f*n01(r.p*420.f)); };
    s.length = [&h](const Root& r) { const Face f = faceAt(h, r.p); return lerpf(.0066f, .0092f, ramp(10, 26, f.x))*lerpf(1, .62f, ramp(40, 54, f.x))*(.75f + .5f*n01(r.p*900.f)); };
    s.flow = [&h, line](const Vec3& q, const Root& r, float) { const Face f = faceAt(h, r.p), g = faceAt(h, q); float half; const float mid = line(g, half), t = ramp(10, 30, f.x), e = (g.y - mid)/half; const Vec3 in(.30f*f.side, 1, 0), out(f.side, .32f - .75f*ramp(34, 50, f.x), -.25f); return lerp(in, out, t) + Vec3(0, -.62f*e*t, 0) + stir(r.p, 500.f, .30f); };
    s.height = [](const Root&, float s_, float) { return .0002f + s_*.16f; }; s.stand = .35f; s.turn = .9f; s.lockSize = .0022f; s.lock = .30f; s.uneven = .15f; s.wave = 0; s.keep0 = 0; s.keep1 = .5f; s.wild = .06f; s.side = [](const Root& r) { return r.p.x > 0 ? 1 : 2; }; return s;
}

// 0..1: does a beard grow here. `lip`: only what stands on the upper lip.
inline float bearded(const Head& h, const Vec3& p, bool lip) {
    const Face f = faceAt(h, p); const float my = (h.m.mouth.y - h.m.eye.y)/h.mm, ch = (h.m.chin.y - h.m.eye.y)/h.mm; if (f.z < -12) return 0;
    const float moust = ramp(29, 23, f.x)*ramp(my + 5.0f, my + 8.0f, f.y - .06f*std::max(0.f, 12 - f.x))*ramp(my + 19, my + 13.5f, f.y + .15f*f.x)*(f.z > 40 ? 1.f : 0.f); if (lip) return moust;
    const float lipHole = ramp(.85f, 1.15f, std::sqrt(sq(f.x/28) + sq((f.y - my + 1)/10.5f)));
    // The edge over the cheek: from the sideburn down to the corner of the mouth.
    const float edge = f.x > 50 ? lerpf(my + 25, 8, ramp(50, 74, f.x)) : lerpf(my + 9, my + 25, ramp(24, 50, f.x));
    const float neck = lerpf(ch + 20, ch - 14, ramp(-10, 60, f.z));
    float g = ramp(edge + 4, edge - 6, f.y)*ramp(neck - 4, neck + 7, f.y)*lipHole; if (f.x < 26 && f.y > my) g = 0; g *= f.z > 0 || f.x > 45 ? 1.f : 0.f;
    const float bare = ramp(11, 6, f.x)*0.f + ramp(4.5f, 7, f.x)*ramp(17, 13, f.x)*ramp(my - 9, my - 12, f.y)*ramp(my - 22, my - 17, f.y)*.55f;      // thin beside the tuft under the lip
    return std::max(g*(1 - bare), moust);
}
inline Style beardBase(const Head& h, const char* name, bool lip, float len) {
    Style s; s.name = name; s.kind = HairKind::Beard; s.grows = [&h, lip](const Root& r) { return bearded(h, r.p, lip)*(.60f + .5f*n01(r.p*260.f)); };
    s.length = [&h, len](const Root& r) { const Face f = faceAt(h, r.p); const float ch = (h.m.chin.y - h.m.eye.y)/h.mm; return len*lerpf(.45f, 1, ramp(12, -45, f.y))*(1 + .55f*ramp(ch + 28, ch + 4, f.y)*ramp(40, 15, f.x))*(.75f + .5f*n01(r.p*330.f)); };
    s.flow = [&h](const Vec3&, const Root& r, float) { const Face f = faceAt(h, r.p); const float my = (h.m.mouth.y - h.m.eye.y)/h.mm; if (f.y > my + 3 && f.x < 32) return Vec3(f.side*(.35f + .035f*f.x), -1, 0) + stir(r.p, 300.f, .25f); return Vec3(-f.side*.10f, -1, .20f*ramp(80, 20, f.x)) + stir(r.p, 200.f, .35f); };
    s.height = [](const Root&, float s_, float) { return .0002f + s_*.42f; }; s.stand = .8f; s.turn = .6f; s.lockSize = .0040f; s.wave = 0; s.keep0 = 0; s.keep1 = .4f; s.wild = .08f; return s;
}
inline Style stubble(const Head& h) { Style s = beardBase(h, "stubble", false, h.anatomical ? .0026f : .0019f); s.guides = 900; s.hairs = h.anatomical ? 24000 : 13000; s.points = 5; s.width = h.anatomical ? .72f : .55f; s.lock = 0; return s; }
inline Style beard(const Head& h) { Style s = beardBase(h, "beard", false, .0125f); s.guides = 1300; s.hairs = 20000; s.points = 9; s.width = .72f; s.lock = .35f; s.uneven = .2f; return s; }
inline Style moustache(const Head& h) { Style s = beardBase(h, "moustache", true, .0115f); s.guides = 260; s.hairs = 2600; s.points = 9; s.width = .75f; s.lock = .3f; s.uneven = .15f; return s; }

// Lashes stand in a row, so they are set one by one: tufts of two to five whose ends lean together.
inline HairAsset lashes(const Head& h, uint32_t seed) {
    HairAsset a; a.name = "lashes"; a.kind = HairKind::Lash; a.points = 9; a.width = h.woman ? .66f : .56f; Dice dice(seed); const int N = kHairPoints; const Vec3 H = h.skin.head;
    for (int eye = 0; eye < 2; ++eye) for (int lid = 0; lid < 2; ++lid) {
        const float sg = eye ? -1.f : 1.f; const bool upper = lid == 0; std::vector<Vec3> row; for (const LashRoot& l : h.lash) if (l.upper == upper && l.p.x*sg > 0) row.push_back(l.p); if (row.size() < 4) continue;
        std::sort(row.begin(), row.end(), [&](const Vec3& p, const Vec3& q) { return p.x*sg < q.x*sg; });
        // The edge of the lid is two millimetres thick; lashes stand at its outer rim.
        const Vec3 ball(h.m.eye.x*sg, h.m.eye.y, h.m.eye.z - .010f);
        for (Vec3& p : row) { const Vec3 away = unit(Vec3(p.x - ball.x, 0, p.z - ball.z)), across(away.z, 0, -away.x); float most = 0, y = p.y; for (const Vec3& q : h.skin.p) { const Vec3 d = q - p; if (std::fabs(d.x) > .005f || std::fabs(dot(d, across)) > .0007f || std::fabs(d.y) > .0006f) continue; const float f = dot(d, away); if (f > most && f < .0036f) { most = f; y = q.y; } } p = p + away*most; p.y = y; }
        for (int k = 0; k < 4; ++k) { std::vector<Vec3> o = row; for (size_t i = 1; i + 1 < row.size(); ++i) o[i] = (row[i-1] + row[i]*2 + row[i+1])*.25f; row = o; }
        std::vector<float> at(1, 0.f); for (size_t i = 1; i < row.size(); ++i) at.push_back(at.back() + length(row[i] - row[i-1])); const float all = at.back();
        auto on = [&](float t) { const float x = saturate(t)*all; size_t k = 0; while (k + 2 < at.size() && at[k+1] < x) ++k; return lerp(row[k], row[k+1], saturate((x - at[k])/std::max(1e-7f, at[k+1] - at[k]))); };
        const int rows = upper ? 2 : 1; const float gap = (upper ? .00036f : .00066f)*(h.woman ? 1.f : 1.25f);
        for (int r = 0; r < rows; ++r) for (float x = .02f*all; x < .985f*all; ) {
            const int many = 2 + (int)(dice()*3.6f); const float lean = dice.in(-.16f, .16f), whole = dice.in(.80f, 1.12f), rise = dice.in(-.10f, .10f); const float midT = (x + gap*many*.5f)/all;
            for (int k = 0; k < many; ++k) { const float t = x/all; x += gap*dice.in(.5f, 1.5f); if (t > .985f) break;
                const float out = saturate(t), reach = lerpf(.55f, 1.f, ramp(0, .55f, out))*(1 - .22f*ramp(.88f, 1, out)); float len = (upper ? (h.woman ? .0100f : .0078f) : (h.woman ? .0050f : .0040f))*reach*whole*dice.in(.78f, 1.08f); if (dice() < .12f) len *= .55f;
                Vec3 p = on(t); p = p + unit(p - ball)*(.0001f - .0003f*r); const Vec3 away = unit(Vec3((p.x - ball.x)*.9f, 0, p.z - ball.z)); const float fan = (out - .42f)*.95f + lean + (midT - t)*9.f*all/.03f*.35f;
                Vec3 dir = unit(away + Vec3(sg*fan, upper ? -.30f + rise : -.50f + rise, 0)); const Vec3 bend(0, upper ? 1.f : .28f, 0); const float seg = len/(N - 1); HairStrand s; const int g = (int)a.seg.size();
                for (int i = 0; i < N; ++i) { HairF4 q; const Vec3 l = p - H; q.x = l.x; q.y = l.y; q.z = l.z; q.w = .0015f; a.rest.push_back(q); q.x = dir.x; q.y = dir.y; q.z = dir.z; q.w = .8f; a.aim.push_back(q); if (!i) { s.root[0] = l.x; s.root[1] = l.y; s.root[2] = l.z; } p = p + dir*seg; dir = unit(dir + bend*(upper ? .098f : .06f)); }
                a.seg.push_back(seg); a.phase.push_back(0); a.hold.push_back(17); for (int e = 0; e < 3; ++e) s.guide[e] = (uint16_t)g; s.share[0] = 65535; s.share[1] = 0; s.length = 255; s.keep = 0; s.stray = 0; s.tint = (uint8_t)(100 + 50*dice()); s.seed = (uint16_t)(dice.g() & 0xffff); a.strand.push_back(s); }
            x += gap*dice.in(.2f, 1.9f); } }
    std::shuffle(a.strand.begin(), a.strand.end(), dice.g); return a;
}

// Grows whatever `id` names; false when there is no such.
inline bool growNamed(const Head& h, const std::string& id, const HairSolid& head, const HairSolid& trunk, HairAsset& out) {
    static const std::map<std::string, Style (*)(const Head&)> all = { {"crop",crop},{"quiff",quiff},{"buzz",buzz},{"swept",swept},{"curls",curls},{"bob",bob},{"waves",waves},{"ponytail",ponytail},{"pixie",pixie},{"ringlets",ringlets},{"brows",brows},{"stubble",stubble},{"beard",beard},{"moustache",moustache} };
    if (id == "lashes") { out = lashes(h, 11); return out.guides() > 0; }
    auto f = all.find(id); if (f == all.end()) return false; const Style st = f->second(h); out = grow(h, st, head, trunk, 7); if (!out.guides()) return false;
    if (id == "ponytail") join(out, tail(h, .36f, .0165f, 5), 9);
    if (st.kind == HairKind::Scalp) hold(out, h.skin, 26); return true;
}
} // namespace hair
