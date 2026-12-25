#pragma once
// Bare hands: one continuous surface from the forearm in the sleeve to the
// fingertips, a man's and a woman's. Shape and joints are in one frame, the
// table of src/anim/Hands.h: x is the back of the hand (+) and the palm (-), y
// goes up to the elbow, z to the thumb, the wrist joint at zero. Millimetres in
// here, because that is how hands are measured.
//
//   shape   a field: tapers along the bones, pads of flesh, tendons, knuckles
//   paint   what is finer than the mesh: creases, wrinkles, nails, veins, pores
//   weights hand bone, then the finger bones (HandBones slots after the body's)
#include "../../../src/anim/Hands.h"
namespace hands {
using namespace pm;
typedef Vec3 V;

static const HandFrame* H;
static bool W;                              // a woman's
static V J[kFingers][4];                    // joints, mm
static float gG, gB, gL;                    // thickness, breadth, length against the man's

static V ax(float back, float down, float thumb) { return V(back*gB, -down*gL, thumb*gB); }
static float taper(const V& p, const V& a, const V& b, float ra, float rb) {
    V d = b - a; float u = saturate(dot(p - a, d)/dot(d, d)); return length(p - a - d*u) - lerpf(ra, rb, u);
}
static float oval(const V& p, const V& c, const V& r) {
    V d = p - c, e(d.x/r.x, d.y/r.y, d.z/r.z); float k = length(e); V g(e.x/r.x, e.y/r.y, e.z/r.z);
    return k*(k - 1)/std::max(length(g), 1e-4f);
}

// Where a point is on a finger: which bone, how far along it, over or under it.
struct Bone { V a, b, t, back, side; float len; };
static Bone B[kFingers][3];
struct Spot { int f, j; float t, back, side, d, r; };      // mm; t from the bone's upper joint

// Half widths of the fingers at the middle of the bones and at the joints:
// knuckle, bone, middle joint, bone, end joint, tip.
static const float kWide[kFingers][6] = {
    { 14.5f, 11.7f, 11.6f, 10.7f, 10.7f, 8.6f },
    { 11.2f,  9.7f,  9.3f,  8.7f,  8.2f, 7.1f },
    { 11.4f,  9.9f,  9.5f,  8.9f,  8.4f, 7.3f },
    { 10.8f,  9.3f,  8.9f,  8.4f,  7.9f, 6.9f },
    {  9.8f,  8.0f,  7.7f,  7.2f,  6.9f, 6.0f },
};
static const float kNail[kFingers][2] = { {7.6f, 14.5f}, {5.7f, 11.8f}, {6.0f, 12.4f}, {5.6f, 11.8f}, {4.6f, 9.6f} };   // half width, length

static void setup(bool woman) {
    H = &handFrame(woman); W = woman; gG = H->girth; gB = H->breadth; gL = H->size;
    for (int f = 0; f < kFingers; ++f) {
        for (int j = 0; j < 4; ++j) J[f][j] = H->joint[f][j]*1000.f;
        for (int j = 0; j < 3; ++j) {
            Bone& o = B[f][j]; o.a = J[f][j]; o.b = J[f][j+1]; o.len = length(o.b - o.a); o.t = (o.b - o.a)*(1/o.len);
            o.side = f == kThumb ? normalize(H->flex[f] - o.t*dot(H->flex[f], o.t)) : H->flex[f]; o.back = normalize(cross(o.side, o.t))*1.f;
            if (dot(o.back, H->pulp[f]) > 0) o.back = o.back*-1.f;
        }
    }
}
static float distSeg(const V& p, const Bone& b) { float u = clampf(dot(p - b.a, b.t), 0.f, b.len); return length(p - b.a - b.t*u); }

static float fingerField(const V& p, int f) {
    const float* w = kWide[f]; const float g = gG; const bool thumb = f == kThumb; float d = 1e3f;
    for (int j = thumb ? 1 : 0; j < 3; ++j) {
        const Bone& b = B[f][j];
        // Into the bone's own frame: across a finger is a little wider than deep.
        V r = p - b.a; float t = dot(r, b.t), n = dot(r, b.back), s = dot(r, b.side);
        const float flat = thumb ? .90f : .955f;
        V q(n/flat, t, s*flat);
        const int k = thumb ? (j - 1)*2 : j*2;
        const float r0 = (thumb && j == 1 ? 12.6f : w[k])*g, rm = w[k+1]*g, r1 = w[std::min(k+2, 5)]*g; const bool end = j == 2;
        const float tip = (thumb ? w[5] : w[5])*g;
        float e;
        if (!end) {
            e = taper(q, V(0,0,0), V(0, b.len*.5f, 0), r0*.985f, rm);
            e = smin(e, taper(q, V(0, b.len*.5f, 0), V(0, b.len, 0), rm, r1*.985f), 3.f);
            // flesh on the soft side between the creases
            e = smin(e, oval(q, V(-2.4f*g, b.len*(j ? .50f : .60f), 0), V(rm*.86f, b.len*(j ? .40f : .32f), rm*.76f)), 3.f);
        } else {
            const float rs = (thumb ? w[4] : w[4])*g;
            e = taper(q, V(0,0,0), V(-.3f, b.len*.52f, 0), rs, rs*.985f);
            e = smin(e, taper(q, V(-.3f, b.len*.5f, 0), V(-.8f, b.len - tip*.98f, 0), rs*.97f, tip), 2.5f);
            e = smin(e, oval(q, V(-2.2f*g, b.len*.60f, 0), V(rs*.84f, b.len*.36f, rs*.86f)), 3.f);      // the pulp
            // the bed the nail lies in, flatter than the finger is round
            e = smax(e, q.x + .040f*q.z*q.z - .93f*rs, 2.0f);
        }
        d = d > 900 ? e : smin(d, e, 2.2f);
    }
    // The middle joint: bone close under the skin on the back, a fold underneath.
    for (int j = 1; j < 3; ++j) {
        const Bone &b = B[f][j], &a = B[f][j-1]; V n = normalize(a.back + b.back), t = normalize(a.t + b.t); V r = p - b.a;
        const float rr = w[thumb ? (j == 1 ? 0 : 2) : j*2]*g; float al = dot(r, t), up = dot(r, n);
        if (std::fabs(al) > 16) continue;
        if (up > 0) d -= (j == 1 ? .45f : .20f)*(W ? .6f : 1.f)*std::exp(-sq(al/(rr*.62f)))*sst(0, rr*.7f, up);
        else        d += (j == 1 ? .75f : .55f)*std::exp(-sq((al + .5f)/2.1f))*sst(rr*.25f, rr*.95f, -up);
    }
    return d;
}

static float field(const V& p) {
    // ---- wrist and forearm: broad and flat, rounder up the sleeve
    V q(p.x, p.y, p.z*lerpf(.66f, .82f, sst(10, 80, p.y)));
    float d = taper(q, V(0, 95, 0), V(0, 8, 0), 27.f*gG, 19.6f*gG);
    d = smin(d, taper(q, V(0, 10, 0), V(1, -14*gL, 0), 19.4f*gG, 17.0f*gG), 6);
    d = smin(d, oval(p, V(8.f*gG, 13, -20.f*gB), V(11, 13, 9)*gG), 7);                      // the head of the ulna
    // ---- the palm: four rays from the wrist to the knuckles
    static const float root[4] = { 14, 5, -5, -13 };
    float palm = 1e3f;
    for (int f = kIndex; f <= kLittle; ++f) {
        const float w = kWide[f][0]*gG; V a = ax(0, 14, root[f-1]), b = J[f][0] + V(-1.5f, 0, 0);
        float r = taper(p, a, b, 13.0f*gG, w*.985f); palm = palm > 900 ? r : smin(palm, r, 9);
    }
    // ---- pads of the palm
    V tm = J[kThumb][1];
    float thenar = taper(p, ax(-6, 15, 17), tm, 13.5f*gG, 12.6f*gG);
    thenar = smin(thenar, oval(p, ax(-13, 40, 25), V(15.5f*gG, 25*gL, 16*gG)), 9);
    float hypo = taper(p, ax(-6, 22, -19), ax(-5, 66, -28), 13.5f*gG, 11.5f*gG);
    hypo = smin(hypo, oval(p, ax(-10, 42, -24), V(11.5f*gG, 28*gL, 12*gG)), 8);
    palm = smin(palm, hypo, 9);
    palm = smin(palm, taper(p, ax(-5.0f, 84, 27), ax(-5.5f, 74, -28), 10.6f*gG, 9.8f*gG), 8);   // the pads under the fingers
    // skin between the fingers
    for (int f = kIndex; f < kLittle; ++f) { V c = (J[f][0] + J[f+1][0])*.5f + V(-6.f, -9.f*gL, 0); palm = smin(palm, oval(p, c, V(5.5f, 9.0f, 7.0f)*gG), 8); }
    d = smin(d, palm, 13);
    d = smin(d, thenar, 10);
    d = smin(d, taper(p, ax(-9, 47, 36), ax(-3, 72, 30), 6.5f*gG, 6.0f*gG), 13);                 // and from the thumb to the forefinger
    // the hollow of the hand
    d += 2.6f*std::exp(-sq((p.y + 58*gL)/20.f) - sq((p.z + 1.f)/15.f))*sst(0, -10, p.x);
    // ---- tendons fan out from the wrist, knuckles stand over them
    if (p.x > -2) {
        const float s = W ? .55f : 1.f, up = sst(0, 8, p.x);
        for (int f = kIndex; f <= kLittle; ++f) {
            V a = ax(0, 6, root[f-1]*.75f), b = J[f][0]; float u = (a.y - p.y)/(a.y - b.y), z = lerpf(a.z, b.z, u);
            d -= s*up*(f == kLittle ? .5f : .85f)*std::exp(-sq((p.z - z)/2.5f))*sst(.08f, .40f, u)*sst(1.12f, .92f, u);
            // the valley between two knuckles
            if (f < kLittle) { V c = (J[f][0] + J[f+1][0])*.5f; d += up*1.7f*s*std::exp(-sq((p.y - c.y + 1)/9.f) - sq((p.z - c.z)/4.2f)); }
        }
        for (int f = kIndex; f <= kLittle; ++f) { V r = p - J[f][0]; d -= up*s*(f == kMiddle ? 1.9f : 1.5f)*std::exp(-sq(r.y/7.5f) - sq(r.z/6.5f)); }
    }
    // ---- fingers: their own union first, so neighbours never grow together
    float fing = 1e3f;
    for (int f = kIndex; f <= kLittle; ++f) { float e = p.y < J[f][0].y + 34 ? fingerField(p, f) : 1e3f; fing = fing > 900 ? e : smin(fing, e, 1.2f); }
    d = smin(d, fing, 5.5f);
    d = smin(d, fingerField(p, kThumb), 7.f);
    return d;
}

#ifndef HANDS_SHAPE_ONLY                    // the wardrobe cuts gloves and cuffs round the shape alone
static Spot spotOf(const V& p) {
    Spot s; s.d = 1e9f; s.f = s.j = 0; s.t = s.back = s.side = 0; s.r = 9;
    for (int f = 0; f < kFingers; ++f) for (int j = 0; j < 3; ++j) {
        const Bone& b = B[f][j]; float r = kWide[f][std::min(j*2 + 1, 5)]*gG, d = distSeg(p, b) - r; if (d >= s.d) continue;
        V q = p - b.a; s.d = d; s.f = f; s.j = j; s.t = dot(q, b.t); s.back = dot(q, b.back); s.side = dot(q, b.side); s.r = r;
    }
    return s;
}

// --------------------------------------------------------------- weights ---
// Along a finger the bones hand over at each joint; across, a point belongs to
// the nearest finger, with a share for the neighbour only where the skin joins them.
static float past(const V& p, int f, int j, float half) {
    V t = j ? normalize(B[f][j-1].t + B[f][j].t) : B[f][0].t; float x = dot(p - J[f][j], t);
    return sst(-half, half, x);
}
static BW weightsAt(V p, int side) {
    float w[kFingers][3] = {}, hand = 1;
    // the thumb takes the ball of the thumb with it, less and less towards the palm
    {
        const Bone& m = B[0][0]; float u = clampf(dot(p - m.a, m.t), 0.f, m.len)/m.len;
        float dm = distSeg(p, m), de = std::min(distSeg(p, B[0][1]), distSeg(p, B[0][2])), g = gG;
        float k = sst(lerpf(33, 25, u)*g, lerpf(11, 13, u)*g, dm);
        if (de < dm + 1) k = std::max(k*sst(18*g, 13*g, de), sst(18.5f*g, 14.5f*g, de));
        k *= past(p, 0, 0, 17);
        // nothing of the forefinger's
        float di = std::min(distSeg(p, B[1][0]) - kWide[1][1]*g, distSeg(p, B[1][1]) - kWide[1][3]*g); k *= sst(-1.5f, 5.f, di + 1.5f - std::min(0.f, std::min(dm, de) - 13*g)*.5f);
        float a = past(p, 0, 1, 9.5f), b = past(p, 0, 2, 6.5f);
        w[0][0] = k*(1-a); w[0][1] = k*a*(1-b); w[0][2] = k*a*b; hand -= k;
    }
    float d[kFingers], best = 1e9f; int bf = 1;
    for (int f = kIndex; f <= kLittle; ++f) { d[f] = 1e9f; for (int j = 0; j < 3; ++j) d[f] = std::min(d[f], distSeg(p, B[f][j]) - kWide[f][j*2+1]*gG); if (d[f] < best) { best = d[f]; bf = f; } }
    float out = dot(p - J[bf][0], B[bf][0].t), mix = lerpf(9.f, .9f, sst(8.f, 25.f, out)), sum = 0, m[kFingers] = {};
    for (int f = kIndex; f <= kLittle; ++f) { m[f] = sq(std::max(0.f, 1 - (d[f] - best)/mix)); sum += m[f]; }
    float left = hand;
    for (int f = kIndex; f <= kLittle; ++f) { if (m[f] <= 0) continue;
        float k = left*m[f]/sum, a = past(p, f, 0, 14.f), b = past(p, f, 1, 7.f), c = past(p, f, 2, 5.5f); b *= a > .5f; c *= b > .5f;
        w[f][0] = k*a*(1-b); w[f][1] = k*a*b*(1-c); w[f][2] = k*a*b*c; hand -= k*a; }
    // the four strongest
    struct E { int b; float w; }; std::vector<E> e; e.push_back({RIG.hand[side], std::max(hand, 0.f)});
    float arm = sst(-26, 34, p.y); e[0].w *= 1 - arm; e.push_back({RIG.lowerarm[side], std::max(hand, 0.f)*arm});
    for (int f = 0; f < kFingers; ++f) for (int j = 0; j < 3; ++j) if (w[f][j] > .002f) e.push_back({fingerBone(W, side, f, j), w[f][j]});
    std::sort(e.begin(), e.end(), [](const E& a, const E& b) { return a.w > b.w; });
    BW o; float t = 0; for (int i = 0; i < 4; ++i) { o.b[i] = i < (int)e.size() ? e[i].b : 0; o.w[i] = i < (int)e.size() ? e[i].w : 0; t += o.w[i]; }
    for (float& x : o.w) x /= t;
    return o;
}

// ----------------------------------------------------------------- paint ---
static float line(const V& p, const std::vector<V>& c, float w) {      // a crease of the palm: (back unused, y, z)
    float d = 1e9f; for (size_t i = 0; i + 1 < c.size(); ++i) { V a = c[i], b = c[i+1]; a.x = b.x = 0; V q(0, p.y, p.z); V ab = b - a; float u = saturate(dot(q - a, ab)/dot(ab, ab)); d = std::min(d, length(q - a - ab*u)); }
    return std::exp(-sq(d/w));
}
static void paint(const S& s, M& m, int side) {
    V p = (s.P - RIG.skel.bindWorldPos[RIG.hand[side]])*1000.f; V N = s.N; if (!side) { p.x = -p.x; N.x = -N.x; }
    const V skin = portrait::skin(W); const Spot q = spotOf(p);
    const bool onFinger = q.d < 6 && (q.f == kThumb ? q.j > 0 : (q.j > 0 || q.t > 10));
    const V back = onFinger ? B[q.f][q.j].back : V(1, 0, 0);
    const float dorsal = sst(-.35f, .45f, dot(N, back)), palmar = 1 - dorsal;
    auto px = tri(SW_SKIN, s.P, s.N, s.fw);
    const float blot = fbm(p*.045f + V(3, side*9.f, 1), 3), fine = noise(p*.55f), grain = noise(p*2.1f);
    // the back tanned and even, the palm paler, warmer and mottled
    V c = mulv(skin, lerp(V(1.02f, .965f, .935f), V(.965f, .945f, .93f), dorsal))*(1 + .05f*blot + .02f*fine + .012f*grain);
    c = lerp(c, mulv(skin, V(1.03f, .86f, .82f)), palmar*(.18f + .22f*std::max(0.f, blot + .2f)));
    float h = px.h*(.55f + .35f*dorsal), r = lerpf(.56f, .53f, dorsal) + .04f*fine, ao = 1;
    auto red = [&](float k, V tone) { c = lerp(c, mulv(skin, tone), saturate(k)); };
    auto groove = [&](float k, float depth, float dark) { h -= depth*k; ao *= 1 - .35f*k*dark; c = mulv(c, V(1 - .20f*k*dark, 1 - .34f*k*dark, 1 - .36f*k*dark)); };
    // ---- the hand itself
    for (int f = kIndex; f <= kLittle; ++f) {
        V k = p - J[f][0]; float at = std::exp(-sq(k.y/9.f) - sq(k.z/8.f))*dorsal; red(.20f*at, V(1.01f, .84f, .79f));
        float wr = std::sin(k.y*2.3f + 1.3f*noise(V(p.z*.35f, f*7.f, 2)) + .02f*k.z*k.z); groove(at*sq(at)*sst(.35f, 1.f, wr), .00010f, .15f);
    }
    if (dorsal > .01f && p.y < 60) {
        // veins, more to be seen on a man; a net of three stems with a branch
        const float s2 = W ? .35f : 1.f; float v = 0;
        static const float vein[5][4] = { {4, -10, 20, -76}, {-2, -14, -3, -72}, {-12, -8, -21, -70}, {2, -34, 17, -52}, {-14, -30, -4, -48} };
        for (auto& e : vein) { V a(0, e[1]*gL, e[0]*gB), b(0, e[3]*gL, e[2]*gB), ab = b - a, w0(0, p.y, p.z); float u = saturate(dot(w0 - a, ab)/dot(ab, ab)); V o = w0 - a - ab*u; float off = o.z + 2.2f*std::sin(p.y*.13f + e[0]) ;
            v = std::max(v, std::exp(-sq(off/1.7f) - sq(o.y/2.f))*sst(0, .15f, u)*sst(1, .8f, u)); }
        v *= dorsal*s2; h += .00042f*v; c = lerp(c, mulv(skin, V(.80f, .90f, .98f)), .26f*v);
    }
    if (palmar > .01f) {
        // heart, head and life, then the small ones across them
        static const auto L = [](std::vector<std::pair<float,float>> a) { std::vector<V> o; for (auto& e : a) o.push_back(V(0, -e.first*gL, e.second*gB)); return o; };
        const std::vector<V> heart = L({{66,-40},{68,-26},{70,-12},{74,2},{80,14},{85,19}}), head = L({{68,40},{64,26},{58,10},{53,-6},{51,-24}}), life = L({{67,40},{62,28},{52,17},{38,10},{22,8},{9,9}});
        const V pj = p + V(0, 1.1f*noise(p*.16f), 1.1f*noise(p*.16f + V(5,5,5)));
        const float in = palmar*(onFinger ? 0.f : 1.f)*sst(-94*gL, -86*gL, p.y);
        groove(in*std::max(line(pj, heart, .95f), std::max(line(pj, head, .90f), line(pj, life, 1.1f)))*(.72f + .5f*noise(p*.09f)), .00032f, .24f);
        float net = std::fabs(noise(V(p.x*.1f, p.y*.23f, p.z*.23f) + V(7,1,4))); groove(in*sst(.035f, 0.f, net), .00011f, .22f);
        float ridges = std::sin((p.y*.8f + p.z*.6f)*5.2f + 2.f*noise(p*.12f)); h += .000014f*ridges*palmar;
        red(.30f*in*sst(-60*gL, -84*gL, p.y), V(1.03f, .82f, .77f)); red(.22f*in*std::exp(-sq((p.y + 40*gL)/22) - sq((p.z + 24*gB)/12)), V(1.03f, .82f, .77f));
    }
    { float wr = 0; for (float y : {3.f, -3.5f}) wr = std::max(wr, std::exp(-sq((p.y - y - .8f*noise(p*.12f) - .004f*p.z*p.z)/.85f))); groove(wr*palmar*sst(30*gB, 14*gB, std::fabs(p.z))*(.7f + .5f*noise(p*.11f)), .00024f, .24f); }   // bracelets of the wrist
    if (onFinger) {
        const Bone& b = B[q.f][q.j]; const float rr = kWide[q.f][std::min(q.j*2 + 1, 5)]*gG;
        // creases at each joint: folds under it, a patch of wrinkles over it
        for (int j = 0; j < 3; ++j) {
            if (q.f == kThumb && !j) continue;
            const V n = j ? normalize(B[q.f][j-1].t + B[q.f][j].t) : B[q.f][0].t; V k = p - J[q.f][j]; float al = dot(k, n) - (j ? 0.f : 19.f*gL), si = dot(k, b.side)/rr;
            if (std::fabs(al) > 13) continue;
            const float un = palmar*sst(1.25f, .7f, std::fabs(si)); al += .35f*noise(V(p.z*.4f, p.x*.4f, j*3.f));
            groove(un*std::exp(-sq((al + (j == 1 ? 1.1f : 0.f))/.70f)), .00030f, .42f);
            if (j == 1 || (j == 0 && q.f != kThumb)) groove(un*std::exp(-sq((al - (j == 1 ? 1.6f : 2.6f))/.60f)), .00018f, .26f);
            if (j == 0) continue;
            const float over = dorsal*std::exp(-sq(al/(j == 1 ? 5.2f : 3.0f)))*sst(1.1f, .45f, std::fabs(si));
            const float wave = std::sin((al + .55f*al*si*si)*(j == 1 ? 2.35f : 3.1f) + .9f*noise(V(si*2.f, al*.2f, q.f*5.f + j)));
            groove(over*sst(.15f, 1.f, wave)*(.75f + .5f*noise(p*.3f)), j == 1 ? .00019f : .00010f, W ? .26f : .38f); red(over*(W ? .14f : .22f), V(.98f, .82f, .76f));
        }
        if (q.j == 2) {
            const float len = b.len, end = sst(len*.35f, len*.9f, q.t); red(.32f*end*(.35f + .65f*palmar), V(1.05f, .84f, .80f));
            // finger prints: more felt in the light than seen
            h += .000016f*palmar*std::sin(length(V(0, q.t - len*.55f, q.side))*8.5f + 1.2f*noise(p*.3f));
            // ---- the nail
            const float nw = kNail[q.f][0]*gG, nl = kNail[q.f][1]*gL, t1 = len + (W ? .6f : -.7f), t0 = t1 - nl;
            const float x = q.side/nw, over = q.t - t0, facing = dot(N, b.back);
            if (facing > .05f || over > nl - 2.5f) {
                // a square with round shoulders at the root, a free edge that follows the fingertip
                const float root = 2.3f*x*x*x*x, edgeIn = (over - root), edgeOut = (nl - (W ? 1.8f : .9f)*x*x - over), edgeSide = (1 - std::fabs(x))*nw;
                const float in = std::min(std::min(edgeIn, edgeOut), edgeSide), up = sst(-.02f, .22f, facing);
                const float plate = sst(-.34f, .34f, in)*up, fold = std::exp(-sq((in + .45f)/.62f))*(edgeOut > .6f ? 1.f : .2f)*up;
                groove(fold, .00020f, .55f); h += .00016f*std::exp(-sq((in + 1.3f)/.7f))*up*(edgeOut > 0 ? 1.f : 0.f);      // the fold of skin round it
                if (plate > 0) {
                    V bed = mulv(skin, V(1.05f, .97f, 1.02f)); const float freeEdge = sst(W ? 1.9f : 1.25f, W ? 1.2f : .60f, edgeOut + .25f*noise(V(x*3.f, q.f*4.f, 1)));
                    const float moon = sst(.3f, -.3f, over - root*.6f - (q.f == kThumb ? 3.3f : q.f == kLittle ? .8f : 2.1f)*(1 - x*x*1.2f));
                    bed = lerp(bed, V(.90f, .80f, .755f), .28f*moon); bed = lerp(bed, mulv(skin, V(1.05f, .87f, .89f)), .35f*sst(3.5f, 1.6f, edgeOut)*(1 - freeEdge)); bed = lerp(bed, V(.90f, .855f, .79f), .85f*freeEdge);
                    const float ridge = noise(V(x*9.f, q.t*.05f, q.f*3.f));
                    c = lerp(c, bed*(1 + .02f*ridge), plate); r = lerpf(r, W ? .24f : .33f, plate); h = lerpf(h, .00010f + .000012f*ridge, plate); ao = lerpf(ao, 1.f, plate);
                }
            }
        }
    }
    m.c = c; m.r = r; m.h = h; m.ao = ao;
}

static TriMesh skinMesh;
static void build(bool woman) {
    setup(woman);
    if (!LOD) {
        Field f = [](const V& p) { return field(p*1000.f)*.001f; };
        TriMesh m; surfaceNets(f, V(-.068f, -.200f*gL - .004f, -.060f), V(.034f, .072f, .078f), .00105f, m);
        dropIslands(m, 1e-4);
        auto tell = [](const char* what, const TriMesh& t) {
            MeshStats st = meshStats(t); int folded = 0; V at; for (size_t k = 0; k + 2 < t.i.size(); k += 3) { const FV &a = t.v[t.i[k]], &b = t.v[t.i[k+1]], &c = t.v[t.i[k+2]];
                V g = normalizeSafe(cross(b.p - a.p, c.p - a.p), V(0,1,0)); if (std::fabs(dot(g, normalizeSafe(a.n + b.n + c.n, V(0,1,0)))) < .5f) { ++folded; at = a.p; } }
            printf("[hands] %s: %zu triangles, open edges %zu (the end in the sleeve), non-manifold %zu, euler %d, folded %d, one at %.1f %.1f %.1f mm\n", what, st.tris, st.openEdges, st.nonManifold, st.euler, folded, at.x*1000, at.y*1000, at.z*1000); };
        tell("net", m);
        DecOpt o; o.err = .00005f; o.maxEdge = .0060f; o.spread = .30f; decimate(&f, m, o);
        V w = RIG.skel.bindWorldPos[RIG.hand[1]]; for (FV& q : m.v) q.p = q.p + w;
        skinMesh = m;
        tell("simplified", m);
    }
    With k; G.atlas = 0; G.group = gAR; G.shade = kShadeSkin; G.dens = 2.5f; G.warp = nullptr;
    G.paint = [](const S& s, M& m) { paint(s, m, 1); };
    G.w = [](const V& p) { return weightsAt((p - RIG.skel.bindWorldPos[RIG.hand[1]])*1000.f, 1); };
    ChartOptions o; o.edgeRadius = .001f; o.lodErr[1] = .0005f; o.lodErr[2] = .0010f;
    const size_t first = PCS.size(); addTriMesh(skinMesh, o); const size_t end = PCS.size();
    // The coarsest level is the one that casts the shadow. It lies a hair under
    // the skin, or its flat triangles come through and speckle it.
    if (LOD == 2) for (size_t i = first; i < end; ++i) for (Vtx& v : PCS[i].v) v.p = v.p - v.n*.0011f;
    for (size_t i = first; i < end; ++i) windByNormals(PCS[i]);
    // The left hand is the right one in a mirror, on the same piece of the atlas.
    instancePieces((int)first, (int)(end - first), [](const V& p) { return V(-p.x, p.y, p.z); });
    for (size_t i = end; i < PCS.size(); ++i) { PCS[i].group = gAL; for (Vtx& v : PCS[i].v) for (int j = 0; j < 4; ++j) {
        int& b = v.w.b[j]; if (v.w.w[j] <= 0) continue;
        b = b == RIG.hand[1] ? RIG.hand[0] : b == RIG.lowerarm[1] ? RIG.lowerarm[0] : b - kFingerPerHand; } }
}
#endif
}
