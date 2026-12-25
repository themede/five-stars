// =============================================================================
//  living.hlsli - flesh that lags behind the bones and skin that lives.
//
//    softFlesh()   vertices: called by skin() in common.hlsli, so every pass and
//                  every piece of clothing moves alike (src/anim/SoftFlesh.h)
//    livingSkin()  pixels of skin: blush, pallor, tan, sweat, goosebumps, veins
//                  (src/game/SkinState.h)
//
//  Both read sixteen words behind the bone palette (gFlesh, gSkinLook) and do
//  nothing while those are zero. Everything is found from the place in the bind
//  pose, never from a texture, so a new body mesh needs no new data.
//  docs/anatomy/living.md
// =============================================================================
#ifndef PM_LIVING_HLSLI
#define PM_LIVING_HLSLI

// ---------------------------------------------------------------- the flesh --
#define FLESH_ZONES 11
// Where a zone is and how far it reaches, metres in the bind pose, and which bones carry its
// flesh. The same numbers as kPlaces in SoftFlesh.cpp; tests/soft_flesh.cpp compares them.
static const float3 kFleshAt[FLESH_ZONES] = {
    float3( 0.000, 0.985, 0.095), float3(-0.078, 1.305, 0.105), float3(0.078, 1.305, 0.105),
    float3(-0.080, 0.925,-0.095), float3( 0.080, 0.925,-0.095), float3(-0.095, 0.740, 0.000), float3(0.095, 0.740, 0.000),
    float3(-0.180, 1.310,-0.015), float3( 0.180, 1.310,-0.015), float3(-0.047, 1.634, 0.060), float3(0.047, 1.634, 0.060) };
static const float3 kFleshReach[FLESH_ZONES] = {
    float3(0.170, 0.220, 0.140), float3(0.088, 0.095, 0.100), float3(0.088, 0.095, 0.100),
    float3(0.110, 0.125, 0.110), float3(0.110, 0.125, 0.110), float3(0.150, 0.180, 0.150), float3(0.150, 0.180, 0.150),
    float3(0.090, 0.115, 0.090), float3(0.090, 0.115, 0.090), float3(0.032, 0.036, 0.042), float3(0.032, 0.036, 0.042) };
#define FLESH_BIT(b) (1u << (b))
static const uint kFleshBones[FLESH_ZONES] = {
    FLESH_BIT(1)|FLESH_BIT(2)|FLESH_BIT(3), FLESH_BIT(3)|FLESH_BIT(4)|FLESH_BIT(8), FLESH_BIT(3)|FLESH_BIT(4)|FLESH_BIT(13),
    FLESH_BIT(1)|FLESH_BIT(2)|FLESH_BIT(18), FLESH_BIT(1)|FLESH_BIT(2)|FLESH_BIT(22), FLESH_BIT(1)|FLESH_BIT(18), FLESH_BIT(1)|FLESH_BIT(22),
    FLESH_BIT(8)|FLESH_BIT(9)|FLESH_BIT(10), FLESH_BIT(13)|FLESH_BIT(14)|FLESH_BIT(15), FLESH_BIT(6), FLESH_BIT(6) };

float3 fleshOffset(uint b)
{
    return (float3(b & 1023u, (b >> 10) & 1023u, (b >> 20) & 1023u) - 512.0) * (0.048 / 511.0);
}

// Where fromZone() stopped counting the distance the surface has no slope that way.
float3 zoneSlope(float3 at, float3 reach, float3 p, float3 d)
{
    float3 raw = (p - at) / reach;
    return float3(abs(raw.x - d.x) < 1e-5 ? d.x : 0, d.y, abs(raw.z - d.z) < 1e-5 ? d.z : 0) / reach;
}
// fromZone() of SoftFlesh.cpp: whatever stands out further than the middle of a zone belongs to it.
float3 fromZone(float3 at, float3 reach, float3 p)
{
    float3 d = (p - at) / reach;
    if (abs(at.z) > .03 && at.y < 1.5 && d.z * at.z > 0) d.z = 0;
    if (abs(at.z) <= .03 && at.x != 0 && at.y < 1.5)                           // a thick limb moves whole
        d.xz *= min(1.0, (at.y < .9 ? .57 : at.y > 1.36 ? .35 : .5) / max(length(d.xz), 1e-6));
    if (at.x == 0 && d.y < 0) d.y *= 1.65;                                    // the belly: held above, free at its lower edge
    return d;
}

void softFlesh(inout float3 pos, inout float3 nrm, float4 weights, uint4 bones)
{
    [branch] if (gFlesh[2].w == 0) return;
    float3 move = 0, turn = 0;
    const float wide = 1.0 + (gFlesh[2].w - 1u) * .001;
    [loop] for (int z = 0; z < FLESH_ZONES; ++z)
    {
        const float3 reach = kFleshReach[z] * float3(z == 0 ? wide : 1.0, 1, 1), d = fromZone(kFleshAt[z], reach, pos);
        float q = dot(d, d);
        if (q >= 1.0) continue;
        uint4 mine = (kFleshBones[z] >> (bones & 31u)) & (uint4)(bones < 32u);     // 32 and up are fingers
        float share = dot(weights, (float4)mine);
        float3 g = zoneSlope(kFleshAt[z], reach, pos, d); if (z == 0 && d.y < 0) g.y *= 1.65;
        float3 o = fleshOffset(gFlesh[z >> 2][z & 3]) * share;
        float k = 1.0 - q;
        move += o * (k * k);
        // The inverse transpose of 1 + o * grad(w): how a bulge that slides turns the surface.
        turn += (4.0 * k * dot(o, nrm)) * g;
    }
    pos += move;
    nrm = normalize(nrm + turn);
}

// ------------------------------------------------------------- the muscles --
// Bellies that thicken when they pull (src/anim/MuscleWork.h). kBellyAt, kBellyReach: the table there.
#define BELLIES 20
static const float3 kBellyAt[BELLIES] = {
    float3(-0.172, 1.285, 0.040), float3(0.172, 1.285, 0.040), float3(-0.178, 1.310,-0.042), float3(0.178, 1.310,-0.042),
    float3(-0.176, 1.075, 0.010), float3(0.176, 1.075, 0.010), float3(-0.205, 1.400, 0.000), float3(0.205, 1.400, 0.000),
    float3(-0.090, 1.345, 0.095), float3(0.090, 1.345, 0.095), float3(-0.100, 0.670, 0.055), float3(0.100, 0.670, 0.055),
    float3(-0.080, 0.930,-0.090), float3(0.080, 0.930,-0.090), float3(-0.095, 0.360,-0.045), float3(0.095, 0.360,-0.045),
    float3(-0.095, 0.660,-0.060), float3(0.095, 0.660,-0.060), float3(-0.125, 1.230,-0.065), float3(0.125, 1.230,-0.065) };
static const float3 kBellyReach[BELLIES] = {
    float3(0.052, 0.085, 0.050), float3(0.052, 0.085, 0.050), float3(0.055, 0.095, 0.050), float3(0.055, 0.095, 0.050),
    float3(0.060, 0.080, 0.060), float3(0.060, 0.080, 0.060), float3(0.055, 0.075, 0.080), float3(0.055, 0.075, 0.080),
    float3(0.085, 0.080, 0.070), float3(0.085, 0.080, 0.070), float3(0.080, 0.150, 0.075), float3(0.080, 0.150, 0.075),
    float3(0.090, 0.100, 0.080), float3(0.090, 0.100, 0.080), float3(0.062, 0.090, 0.055), float3(0.062, 0.090, 0.055),
    float3(0.080, 0.150, 0.075), float3(0.080, 0.150, 0.075), float3(0.070, 0.130, 0.080), float3(0.070, 0.130, 0.080) };
static const uint kBellyBones[BELLIES] = {
    FLESH_BIT(8)|FLESH_BIT(9)|FLESH_BIT(10), FLESH_BIT(13)|FLESH_BIT(14)|FLESH_BIT(15), FLESH_BIT(8)|FLESH_BIT(9)|FLESH_BIT(10), FLESH_BIT(13)|FLESH_BIT(14)|FLESH_BIT(15),
    FLESH_BIT(9)|FLESH_BIT(10)|FLESH_BIT(11), FLESH_BIT(14)|FLESH_BIT(15)|FLESH_BIT(16), FLESH_BIT(4)|FLESH_BIT(8)|FLESH_BIT(9), FLESH_BIT(4)|FLESH_BIT(13)|FLESH_BIT(14),
    FLESH_BIT(3)|FLESH_BIT(4)|FLESH_BIT(8), FLESH_BIT(3)|FLESH_BIT(4)|FLESH_BIT(13), FLESH_BIT(1)|FLESH_BIT(18)|FLESH_BIT(19), FLESH_BIT(1)|FLESH_BIT(22)|FLESH_BIT(23),
    FLESH_BIT(1)|FLESH_BIT(2)|FLESH_BIT(18), FLESH_BIT(1)|FLESH_BIT(2)|FLESH_BIT(22), FLESH_BIT(18)|FLESH_BIT(19)|FLESH_BIT(20), FLESH_BIT(22)|FLESH_BIT(23)|FLESH_BIT(24),
    FLESH_BIT(1)|FLESH_BIT(18)|FLESH_BIT(19), FLESH_BIT(1)|FLESH_BIT(22)|FLESH_BIT(23), FLESH_BIT(2)|FLESH_BIT(3)|FLESH_BIT(4), FLESH_BIT(2)|FLESH_BIT(3)|FLESH_BIT(4) };

void muscleBulge(inout float3 pos, inout float3 nrm, float4 weights, uint4 bones)
{
    [branch] if (!any(gMuscle[0] | gMuscle[1])) return;
    float rise = 0; float3 slope = 0;
    [loop] for (int b = 0; b < BELLIES; ++b)
    {
        float3 d = fromZone(kBellyAt[b], kBellyReach[b], pos);
        float q = dot(d, d);
        if (q >= 1.0) continue;
        uint4 mine = (kBellyBones[b] >> (bones & 31u)) & (uint4)(bones < 32u);
        float h = ((gMuscle[b >> 4][(b >> 2) & 3] >> ((b & 3) * 8)) & 255u) * (0.014 / 255.0) * dot(weights, (float4)mine), k = 1.0 - q;
        rise += h * (k * k);
        slope -= (4.0 * h * k) * zoneSlope(kBellyAt[b], kBellyReach[b], pos, d);
    }
    pos += nrm * rise;                                                        // out of the body, the sleeve as far as the skin
    nrm = normalize(nrm - (slope - nrm * dot(slope, nrm)));
}

// ----------------------------------------------------------------- the skin --
float4 lookBytes(uint v) { return float4(v & 255u, (v >> 8) & 255u, (v >> 16) & 255u, v >> 24) / 255.0; }

// Whole numbers in, 0 .. 1 out. In integers: with frac(sin()) the compiler rounds a corner differently in two neighbouring
// cells, and the noise falls apart into boxes.
float lvHash(float2 p)
{
    uint2 q = uint2(int2(floor(p + .5)));
    uint h = q.x * 1597334677u ^ q.y * 3812015801u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return float(h >> 8) / 16777215.0;
}
float lvNoise(float2 p)
{
    float2 i = floor(p), f = p - i; f = f * f * (3 - 2 * f);
    return lerp(lerp(lvHash(i), lvHash(i + float2(1, 0)), f.x), lerp(lvHash(i + float2(0, 1)), lvHash(i + 1), f.x), f.y);
}
// Round bumps scattered through space, a share `dense` of the cells: x height 0..1, y how much of a drop it is.
float2 lvDots(float3 p, float cell, float dense)
{
    float3 g = p / cell - .5, b = floor(g); float2 r = 0;
    for (int k = 0; k < 8; ++k)
    {
        float3 c = b + float3(k & 1, (k >> 1) & 1, k >> 2);
        float2 n = c.xy + c.z * float2(37, 17);
        float3 h = float3(lvHash(n), lvHash(n + float2(5003, 0)), lvHash(n + float2(0, 7001)));
        float3 d = p / cell - (c + .25 + .5 * h);
        float e = exp(-lerp(9.0, 20.0, h.x) * dot(d, d)) * step(h.y, dense);
        r = max(r, float2(e, smoothstep(.25, .6, e)));
    }
    return r;
}

// Smooth noise in space: one coordinate folded out of two stands still along a line on a round limb and draws boxes there.
float lvNoise3(float3 p)
{
    float3 i = floor(p), f = p - i; f = f * f * (3 - 2 * f);
    float2 a = i.xy + i.z * float2(37.0, 17.0), b = a + float2(37.0, 17.0);
    return lerp(lerp(lerp(lvHash(a), lvHash(a + float2(1, 0)), f.x), lerp(lvHash(a + float2(0, 1)), lvHash(a + 1), f.x), f.y),
                lerp(lerp(lvHash(b), lvHash(b + float2(1, 0)), f.x), lerp(lvHash(b + float2(0, 1)), lvHash(b + 1), f.x), f.y), f.z);
}

// The veins under the skin of an arm that hangs, thumb forward. (angle, height) of both ends: radians round the arm, 0 on the
// outside and pi/2 in front; millimetres of the bind pose. Cephalic, basilic, the slanting one in the bend of the elbow, the
// median of the forearm, then side branches. After the usual plate of the superficial veins (Gray's Anatomy); no two people are alike.
#define VEINS 19
#define VEIN_TRUNKS 12
static const float4 kVein[VEINS] = {
    float4( 1.00,  905,  1.25, 1010), float4( 1.25, 1010, 1.15, 1110), float4(1.15, 1110, 1.00, 1175), float4(1.00, 1175, .85, 1290), float4(.85, 1290, .75, 1400),
    float4(-1.90,  910, -2.40, 1030), float4(-2.40, 1030,-3.10, 1120), float4(-3.10, 1120,-3.50, 1190), float4(-3.50, 1190,-3.50, 1280),
    float4( 1.15, 1125,  2.75, 1195), float4( 3.00,  930, 2.40, 1040), float4(2.40, 1040, 2.05, 1163),
    float4( 1.23, 1000,   .30, 1065), float4(  .30, 1065, -.10, 1125), float4(-2.20, 985,-1.20, 1055), float4( .35,  900, 1.20,  985),
    float4( 1.15, 1085,  1.95, 1030), float4(-2.65, 1060,-3.60, 1015), float4( .92, 1240,  1.60, 1300) };
float lvVeins(float around, float y, float radius, float seed, float px)
{
    float s = frac(seed * .137) - .5, t = frac(seed * .311) - .5;
    around += .30 * s + 4.5 / 36.0 * (2 * lvNoise(float2(y * .022, seed)) - 1) + 1.6 / 36.0 * (2 * lvNoise(float2(y * .085, seed + 9)) - 1);
    y += 24.0 * t + 5.0 * (2 * lvNoise(float2(around * 1.7, seed + 4)) - 1);
    float best = 0;
    [loop] for (int i = 0; i < VEINS; ++i)
    {
        if (i >= VEIN_TRUNKS - 2 && lvHash(float2(i * 7.0, seed)) < .4) continue;         // which side branches one has is his own
        float4 v = kVein[i];
        float2 p = float2(around - v.x, y - v.y), e = float2(v.z - v.x, v.w - v.y);
        p.x = (p.x - 6.2831853 * round((p.x - .5 * e.x) / 6.2831853)) * radius; e.x *= radius;
        float2 d = p - e * saturate(dot(p, e) / dot(e, e));
        float half_ = max(i < VEIN_TRUNKS ? 2.1 : 1.5, px), k = saturate(1 - dot(d, d) / (half_ * half_));
        best = max(best, k * k * (i < VEIN_TRUNKS ? 1.0 : .55));
    }
    return best;
}

// Drops that run down. `u` round the body and `v` up it, millimetres. x height, y coverage.
float2 lvRuns(float u, float v, float amount, float seed, float stretch)       // stretch: millimetres of skin to one of u
{
    const float wide = 12.0;
    float c = floor(u / wide), h = lvHash(float2(c, seed)), g = lvHash(float2(c + 17.0, seed));
    if (h > amount * .75) return 0;
    float long_ = lerp(110.0, 210.0, g), at = frac((v + gCamPos.w * lerp(7.0, 19.0, h)) / long_ + g);
    float x = (u - (c + .5 + .20 * sin(v * .11 + g * 40.0) + .10 * sin(v * .29 + h * 70.0)) * wide) * stretch;
    float drop = exp(-pow((at * long_ - 2.2) / 2.0, 2.0)), trail = exp(-at * 4.2) * step(2.0 / long_, at);
    float half_ = lerp(.75, 1.7, drop), a = saturate(1.0 - x * x / (half_ * half_));
    return float2(a * (.35 * trail + drop), smoothstep(0, .3, a) * saturate(trail * 1.3 + drop));
}

// The head of the bodies made by forge/lib/anatomy carries no portrait tag and has other proportions. This puts a
// point of it, millimetres of the bind pose, where the same feature lies on the portraits: eyes 1690, lips 1620.
static float gRainOnSkin = 0;                       // 0 .. 1, set before livingSkin()
bool lvNewHead(int raw, float3 rest, float arm) { return raw == 101 && rest.y > 1.545 && arm < .3; }
float3 lvHeadOf(float3 rest)
{
    float3 mm = rest * 1000.0;
    float y = mm.y > 1690 ? .5 + (mm.y - 1690) / 1.085 : .5 + (mm.y - 1690) * (62.5 / 70.0);
    return float3(mm.x * .94, y, mm.z / 1.085);
}

// `rest` metres in the bind pose, `arm` share of the arm bones, `head` millimetres of the head (portraitLocal).
void livingSkin(float3 rest, float arm, bool portrait, float3 head, float3 wpos,
                inout float3 N, inout float3 base, inout float rough)
{
    [branch] if ((gSkinLook.w >> 24) == 0) return;
    const float3 N0 = N, base0 = base; const float rough0 = rough, here = float(gSkinLook.w >> 24) / 255.0;    // here: fades with the distance
    const float4 mood = lookBytes(gSkinLook.x), wetv = lookBytes(gSkinLook.y), tans = lookBytes(gSkinLook.z), more = lookBytes(gSkinLook.w);
    const float blush = mood.x, pallor = mood.y, blue = mood.z, goose = mood.w, rain = .75 * gRainOnSkin, sweat = max(wetv.x, rain), run = max(wetv.y, rain), face = more.y, seed = more.z * 255.0;

    // Where on the body this is.
    const float3 mm = rest * 1000.0;
    const float side = rest.x < 0 ? -1.0 : 1.0, ax = abs(head.x);
    arm = smoothstep(.3, .7, arm);
    const float wob = 5.0 * (lvNoise(float2(mm.x + mm.z, mm.z - mm.x) * .04) - .5);
    const float upper = arm * smoothstep(1262, 1286, mm.y + wob), fore = arm - upper;
    // A T-shirt lies on the shoulders: its hole is a ring round the root of the neck, lower in front, 80 mm to each side.
    const float collar = 1480 - 48 * smoothstep(-20, 70, mm.z) + 1.3 * max(0, abs(mm.x) - 66) + 26 * pow(min(abs(mm.x), 66) / 66, 2);
    const float top = (1 - arm) * smoothstep(collar - 9, collar + 9, mm.y + wob);
    const float leg = (1 - arm) * (1 - smoothstep(880, 920, mm.y)), trunk = saturate(1 - arm - top - leg);
    float cheek = 0, nose = 0, ear = 0, brow = 0, lips = 0, eyes = 0;
    if (portrait)
    {
        float front = smoothstep(20, 60, head.z);
        cheek = .66 * exp(-pow((ax - 42) / 36, 2) - pow((head.y + 24) / 33, 2)) * smoothstep(-5, 50, head.z);
        nose = exp(-pow(ax / 13, 2) - pow((head.y + 32) / 13, 2)) * smoothstep(70, 86, head.z);
        ear = smoothstep(65, 72, ax) * smoothstep(-52, -40, head.y) * (1 - smoothstep(20, 34, head.y));
        brow = exp(-pow(ax / 46, 2) - pow((head.y - 40) / 19, 2)) * front;
        lips = saturate(1.25 * exp(-pow((head.y + 62) / lerp(7.5, 3.5, saturate(ax / 26)), 2) - pow(ax / 20, 2) * .8)) * front;
        eyes = exp(-pow((ax - 31) / 19, 4) - pow(head.y / 12, 4)) * front;
    }
    const float neck = portrait ? 1 - smoothstep(-112, -84, head.y) : 0;

    // Pigment and blood as they are: something that swallows light in the skin, so the same
    // blush is strong on pale skin and faint on dark, and nobody turns grey or pink-painted.
    const float light = saturate(dot(base, float3(.2126, .7152, .0722)) * 3.2);
    const float tan_ = top * tans.x + fore * tans.y + upper * tans.z + trunk * tans.w + leg * more.x;
    float3 soak = float3(.24, .50, .80) * ((tan_ - .35) * lerp(.45, 1.0, light) * (1 - .6 * lips));
    const float patchy = .72 + .38 * lvNoise3(mm * .055) + .18 * lvNoise3(mm * .14 + 7.0);
    float red = blush * (portrait ? max(max(cheek, nose * .8), max(ear * .75, .50 * brow)) * .85 + lerp(.40, .30, neck) + .30 * neck * patchy
                                  : .30 * (trunk + top) * smoothstep(1220, 1420, mm.y) * patchy + lerp(.16, .30, (1 - arm) * smoothstep(1400, 1530, mm.y)));
    red = saturate(red + face * saturate(cheek + nose + ear)) * patchy;
    red *= lerp(.45, 1.0, light);                                             // under dark skin the same blood hardly shows
    soak += float3(.02, .40, .31) * red;
    // Hands go cold first and most, hers more than his.
    const float female = wetv.w, hand = arm * (1 - smoothstep(890, 925, mm.y));
    soak -= float3(.02, .12, .09) * lerp(.45, 1.0, light) * pallor * (1 + hand * lerp(.2, .4, female)) * (1 - .5 * lips);
    soak += float3(.42, .22, .02) * blue * lips + float3(.09, .04, .0) * blue * (portrait ? .5 * eyes + .35 * neck : .35 + hand * lerp(.20, .40, female));
    // Cold skin is not chalk: between pale islands the blood stands in the small veins and draws a violet net (cutis marmorata).
    [branch] if (blue > .05 && !portrait)
    {
        const float3 bent = mm * .034 + .9 * (float3(lvNoise3(mm * .045), lvNoise3(mm * .045 + 31.0), lvNoise3(mm * .045 + 67.0)) - .5);
        float net = 1 - smoothstep(.0, .17, abs(lvNoise3(bent + 3.0) - .5)), away = 1 - smoothstep(1.5, 4.0, length(fwidth(mm)));
        net = lerp(.35, net, away);                                          // further off the net is one even tint
        soak += float3(.05, .15, .06) * net * blue * lerp(.45, 1.0, light) * saturate(leg + .5 * arm + .25 * trunk) * lerp(.6, 1.0, female) * patchy;
    }
    base *= exp(-soak);
    base = lerp(base, dot(base, float3(.2126, .7152, .0722)).xxx * float3(1.03, 1.0, .95), .05 * lerp(.45, 1.0, light) * pallor);

    // How much of the way down the body is the way down in the world, along the skin: 1 on somebody who stands,
    // 0 on what is level, negative on a raised arm. Water does not run up.
    const float3 wx = ddx(wpos), wy = ddy(wpos), w1 = cross(wy, N), w2 = cross(N, wx);
    const float wd = dot(wx, w1);
    const float3 upBody = (ddx(rest.y) * w1 + ddy(rest.y) * w2) / (abs(wd) > 1e-14 ? wd : 1e-14), upWorld = float3(0, 1, 0) - N * N.y;
    const float facing = smoothstep(.30, .70, dot(N, normalize(gCamPos.xyz - wpos)));     // at the edge of an arm a thin line breaks into dashes
    const float falls = smoothstep(.25, .65, dot(upBody, upWorld)) * facing;

    // Relief, as one height in millimetres. Each kind fades before it becomes finer than a pixel.
    const float px = length(fwidth(mm));
    float height = 0, drops = 0;
    const float around = atan2(mm.z, (mm.x - side * 177) * side);        // round the arm: 0 on the outside
    [branch] if (goose > .02 && px < 1.3)
    {
        float skin_ = portrait ? lerp(.12, 1.0, neck) : 1.0;
        // Where no hair grows, none stands up: the palm, the last joints of the fingers, the sole.
        skin_ *= 1 - arm * saturate((1 - smoothstep(800, 830, mm.y)) + (1 - smoothstep(895, 915, mm.y)) * smoothstep(-2, 6, (side * 177 - mm.x) * side));
        skin_ *= arm > .5 ? 1.0 : smoothstep(18, 32, mm.y);
        height += lvDots(mm, 2.5, .85).x * .20 * goose * skin_ * (1 - smoothstep(.5, 1.3, px));
    }
    const float vein = arm * wetv.z;
    [branch] if (vein > .02 && px < 3.0)
    {
        float line_ = lvVeins(around, mm.y, clamp(length(float2(mm.x - side * 177, mm.z)), 18, 60), seed, px) * vein * facing * (1 - smoothstep(1.2, 3.0, px));
        height += .55 * line_;
        base *= exp(-float3(.20, .06, .015) * line_);
    }
    const float zone = portrait ? saturate(.30 + brow + .8 * nose + .7 * neck + .8 * exp(-pow(ax / 20, 2) - pow((head.y + 50) / 7, 2)) + .4 * cheek) * (1 - eyes) * (1 - .7 * lips)
                                : saturate(.9 * trunk + top + .65 * arm + .35 * leg);
    [branch] if (sweat > .01)
    {
        float film = saturate(sweat * zone * (.10 + 1.6 * lvNoise3(mm * .075) * lvNoise3(mm * .23 + 5.0)));
        [branch] if (px < 1.6)
        {
            float2 d = lvDots(mm, 2.9, .45 * saturate(sweat * 1.3 - .25) * zone) * (1 - smoothstep(.7, 1.6, px));
            height += .20 * d.x; drops = max(drops, d.y);
        }
        [branch] if (run > .02 && px < 1.2)
        {
            float u = arm > .5 ? around * 36.0 : leg > .5 ? atan2(mm.x - side * 95, mm.z) * 62.0 : atan2(mm.x, mm.z + 12.0) * (portrait ? 78.0 : 120.0);
            const float real = arm > .5 ? length(float2(mm.x - side * 177, mm.z)) : leg > .5 ? length(float2(mm.x - side * 95, mm.z)) : length(float2(mm.x, mm.z + 12));
            const float stretch = clamp(real / (arm > .5 ? 36.0 : leg > .5 ? 62.0 : portrait ? 78.0 : 120.0), .6, 3.0);      // round a stout belly the same angle is more skin
            float2 r = lvRuns(u, mm.y, run * (portrait ? 1.0 : zone), seed, stretch) * (portrait ? (1 - smoothstep(44, 66, head.y)) * (1 - eyes) : 1.0) * falls * (1 - smoothstep(.5, 1.2, px));
            // The way round is counted anew on every limb: a run ends before the border instead of being cut by it.
            r *= portrait ? 1.0 : (1 - smoothstep(1532, 1548, mm.y)) * smoothstep(0, .5, abs(arm - .5) * 2 - .3) * smoothstep(3, 18, abs(mm.y - 900) + 100 * arm);
            height += .24 * r.x; drops = max(drops, r.y);      // water lies flat on skin: a run is 2 mm wide and a quarter high
        }
        rough = min(rough, lerp(rough, .27, film * .95));       // never drier than the rain made it
        rough = min(rough, lerp(rough, .20, drops));
        base *= 1 - .08 * film;              // a film lets less light back out; a drop gathers it again
    }
    // The height turned into a tilt without any tangent (Mikkelsen 2010).
    [branch] if (goose > .02 || vein > .02 || sweat > .01)
    {
        float3 px_ = ddx(wpos), py_ = ddy(wpos), r1 = cross(py_, N), r2 = cross(N, px_);
        float det = dot(px_, r1);
        float3 g = sign(det) * (ddx(height) * r1 + ddy(height) * r2) * .001;
        g *= min(1.0, .45 * abs(det) / max(length(g), 1e-20));                 // no steeper than 24 degrees: a pixel that tips over glitters
        float3 t = abs(det) * N - g;
        if (dot(t, t) > 1e-20) N = normalize(t);
    }
    base = lerp(base0, base, here); rough = lerp(rough0, rough, here); N = normalize(lerp(N0, N, here));
}
#endif
