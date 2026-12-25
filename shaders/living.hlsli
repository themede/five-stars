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
    float3( 0.000, 1.060, 0.095), float3(-0.078, 1.305, 0.105), float3(0.078, 1.305, 0.105),
    float3(-0.080, 0.925,-0.095), float3( 0.080, 0.925,-0.095), float3(-0.095, 0.740, 0.000), float3(0.095, 0.740, 0.000),
    float3(-0.180, 1.310,-0.015), float3( 0.180, 1.310,-0.015), float3(-0.047, 1.634, 0.060), float3(0.047, 1.634, 0.060) };
static const float3 kFleshReach[FLESH_ZONES] = {
    float3(0.170, 0.160, 0.140), float3(0.088, 0.095, 0.100), float3(0.088, 0.095, 0.100),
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

void softFlesh(inout float3 pos, inout float3 nrm, float4 weights, uint4 bones)
{
    [branch] if (gFlesh[2].w == 0) return;
    float3 move = 0, turn = 0;
    [loop] for (int z = 0; z < FLESH_ZONES; ++z)
    {
        float3 d = (pos - kFleshAt[z]) / kFleshReach[z];
        float q = dot(d, d);
        if (q >= 1.0) continue;
        uint4 mine = (kFleshBones[z] >> (bones & 31u)) & (uint4)(bones < 32u);     // 32 and up are fingers
        float share = dot(weights, (float4)mine);
        float3 o = fleshOffset(gFlesh[z >> 2][z & 3]) * share;
        float k = 1.0 - q;
        move += o * (k * k);
        // The inverse transpose of 1 + o * grad(w): how a bulge that slides turns the surface.
        turn += (4.0 * k * dot(o, nrm)) * d / kFleshReach[z];
    }
    pos += move;
    nrm = normalize(nrm + turn);
}

// ----------------------------------------------------------------- the skin --
float4 lookBytes(uint v) { return float4(v & 255u, (v >> 8) & 255u, (v >> 16) & 255u, v >> 24) / 255.0; }

float lvHash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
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
        float3 h = frac(sin(float3(dot(c, float3(127.1, 311.7, 74.7)), dot(c, float3(269.5, 183.3, 246.1)), dot(c, float3(113.5, 271.9, 124.6)))) * 43758.5453);
        float3 d = p / cell - (c + .25 + .5 * h);
        float e = exp(-lerp(9.0, 20.0, h.x) * dot(d, d)) * step(h.y, dense);
        r = max(r, float2(e, smoothstep(.25, .6, e)));
    }
    return r;
}

// A winding line of one width: where the noise crosses its middle, by the distance to it and not by its value.
float lvLine(float2 q, float2 f, float2 at, float half_)
{
    float n = lvNoise(q * f + at), x = lvNoise((q + float2(1, 0)) * f + at) - n, y = lvNoise((q + float2(0, 1)) * f + at) - n;
    float steep = length(float2(x, y));                                       // on a flat stretch there is no line, only a blot
    return smoothstep(half_, half_ * .25, abs(n - .5) / max(steep, .001)) * smoothstep(.007, .016, steep);
}

// Drops that run down. `u` round the body and `v` up it, millimetres. x height, y coverage.
float2 lvRuns(float u, float v, float amount, float seed)
{
    const float wide = 12.0;
    float c = floor(u / wide), h = lvHash(float2(c, seed)), g = lvHash(float2(c + 17.0, seed));
    if (h > amount * .75) return 0;
    float long_ = lerp(110.0, 210.0, g), at = frac((v + gCamPos.w * lerp(7.0, 19.0, h)) / long_ + g);
    float x = u - (c + .5 + .20 * sin(v * .11 + g * 40.0) + .10 * sin(v * .29 + h * 70.0)) * wide;
    float drop = exp(-pow((at * long_ - 2.2) / 2.0, 2.0)), trail = exp(-at * 4.2) * step(2.0 / long_, at);
    float half_ = lerp(.75, 1.7, drop), a = saturate(1.0 - x * x / (half_ * half_));
    return float2(sqrt(a) * (.35 * trail + drop), smoothstep(0, .3, a) * saturate(trail * 1.3 + drop));
}

// `rest` metres in the bind pose, `arm` share of the arm bones, `head` millimetres of the head (portraitLocal).
void livingSkin(float3 rest, float arm, bool portrait, float3 head, float3 wpos,
                inout float3 N, inout float3 base, inout float rough)
{
    [branch] if ((gSkinLook.w >> 24) == 0) return;
    const float4 mood = lookBytes(gSkinLook.x), wetv = lookBytes(gSkinLook.y), tans = lookBytes(gSkinLook.z), more = lookBytes(gSkinLook.w);
    const float blush = mood.x, pallor = mood.y, blue = mood.z, goose = mood.w, sweat = wetv.x, run = wetv.y, face = more.y, seed = more.z * 255.0;

    // Where on the body this is.
    const float3 mm = rest * 1000.0;
    const float side = rest.x < 0 ? -1.0 : 1.0, ax = abs(head.x);
    arm = smoothstep(.3, .7, arm);
    const float wob = 5.0 * (lvNoise(float2(mm.x + mm.z, mm.z - mm.x) * .04) - .5);
    const float upper = arm * smoothstep(1262, 1286, mm.y + wob), fore = arm - upper;
    const float collar = 1476 - 34 * smoothstep(-20, 70, mm.z) * (1 - smoothstep(20, 90, abs(mm.x)));
    const float top = (1 - arm) * smoothstep(collar - 9, collar + 9, mm.y + wob);
    const float leg = (1 - arm) * (1 - smoothstep(880, 920, mm.y)), trunk = saturate(1 - arm - top - leg);
    float cheek = 0, nose = 0, ear = 0, brow = 0, lips = 0, eyes = 0;
    if (portrait)
    {
        float front = smoothstep(20, 60, head.z);
        cheek = exp(-pow((ax - 39) / 19, 2) - pow((head.y + 27) / 17, 2)) * smoothstep(0, 45, head.z);
        nose = exp(-pow(ax / 13, 2) - pow((head.y + 32) / 13, 2)) * smoothstep(70, 86, head.z);
        ear = smoothstep(65, 72, ax) * smoothstep(-52, -40, head.y) * smoothstep(34, 20, head.y);
        brow = exp(-pow(ax / 46, 2) - pow((head.y - 40) / 19, 2)) * front;
        lips = saturate(1.4 * exp(-pow((head.y + 62) / 7.5, 2) - pow(ax / 23, 4))) * front;
        eyes = exp(-pow((ax - 31) / 19, 4) - pow(head.y / 12, 4)) * front;
    }
    const float neck = portrait ? smoothstep(-84, -112, head.y) : 0;

    // Pigment and blood as they are: something that swallows light in the skin, so the same
    // blush is strong on pale skin and faint on dark, and nobody turns grey or pink-painted.
    const float light = saturate(dot(base, float3(.2126, .7152, .0722)) * 3.2);
    const float tan_ = top * tans.x + fore * tans.y + upper * tans.z + trunk * tans.w + leg * more.x;
    float3 soak = float3(.24, .50, .80) * ((tan_ - .35) * lerp(.45, 1.0, light) * (1 - .6 * lips));
    const float patchy = .72 + .56 * lvNoise(float2(mm.x * 1.3 + mm.z, mm.y) * .055);
    float red = blush * (portrait ? max(max(cheek, nose * .8), max(ear * .75, .26 * brow)) + .16 + .30 * neck * patchy
                                  : .28 * (trunk + top) * smoothstep(1220, 1420, mm.y) * patchy + .16);
    red = saturate(red + face * saturate(cheek + nose + ear)) * patchy;
    soak += float3(.02, .40, .31) * red;
    soak -= float3(.02, .16, .13) * pallor * (1 - .5 * lips);
    soak += float3(.42, .22, .02) * blue * lips + float3(.09, .04, .0) * blue * (portrait ? .5 * eyes + .25 * neck : .35);
    base *= exp(-soak);
    base = lerp(base, dot(base, float3(.2126, .7152, .0722)).xxx * float3(1.03, 1.0, .95), .30 * pallor);

    // Relief, as one height in millimetres. Each kind fades before it becomes finer than a pixel.
    const float px = length(fwidth(mm));
    float height = 0, drops = 0;
    const float around = atan2(mm.z, (mm.x - side * 177) * side);        // round the arm: 0 on the outside
    [branch] if (goose > .02 && px < 1.3)
    {
        float skin_ = portrait ? lerp(.12, .8, neck) : 1.0;
        height += lvDots(mm, 2.5, .85).x * .20 * goose * skin_ * (1 - smoothstep(.5, 1.3, px));
    }
    const float vein = arm * wetv.z;
    [branch] if (vein > .02 && px < 3.0)
    {
        float2 q = float2(around * 36.0, mm.y); q.x += 9.0 * lvNoise(float2(q.y * .021, 3.1 + seed)) + 5.0 * lvNoise(q * .05);
        float a = lvLine(q, float2(.062, .0105), float2(0, seed), 2.4), b = lvLine(q, float2(.10, .019), float2(31.0, 7.0), 1.6) * .7;
        float where_ = (1 - smoothstep(2.2, 2.9, abs(around))) * lerp(1.0, .55, upper) * smoothstep(.25, .55, lvNoise(q * float2(.03, .008) + 11.0) + .25 * fore);
        float line_ = max(a, b) * where_ * vein * (1 - smoothstep(1.2, 3.0, px));
        height += .9 * line_;
        base *= exp(-float3(.20, .06, .015) * line_);
    }
    const float zone = portrait ? saturate(.30 + brow + .8 * nose + .7 * neck + .8 * exp(-pow(ax / 20, 2) - pow((head.y + 50) / 7, 2)) + .4 * cheek) * (1 - eyes) * (1 - .7 * lips)
                                : saturate(.9 * trunk + .65 * arm + .35 * leg);
    [branch] if (sweat > .01)
    {
        float film = sweat * zone * (.35 + 1.1 * lvNoise(float2(mm.x + mm.z, mm.y) * .09) * lvNoise(float2(mm.x - mm.z, mm.y) * .31 + 5.0) + .2);
        [branch] if (px < 1.0)
        {
            float2 d = lvDots(mm, 2.9, .45 * saturate(sweat * 1.3 - .25) * zone) * (1 - smoothstep(.35, 1.0, px));
            height += .34 * d.x; drops = max(drops, d.y);
        }
        [branch] if (run > .02 && px < 2.2)
        {
            float u = arm > .5 ? around * 36.0 : atan2(mm.x, mm.z + 12.0) * (portrait ? 78.0 : 120.0);
            float2 r = lvRuns(u, mm.y, run, seed) * (portrait ? smoothstep(66, 44, head.y) * (1 - eyes) : 1.0) * (1 - smoothstep(1.0, 2.2, px));
            height += .6 * r.x; drops = max(drops, r.y);
        }
        rough = lerp(rough, .31, saturate(film) * .8);
        rough = lerp(rough, .09, drops);
        base *= 1 - .10 * saturate(film);              // a film lets less light back out; a drop gathers it again
    }
    // The height turned into a tilt without any tangent (Mikkelsen 2010).
    [branch] if (goose > .02 || vein > .02 || sweat > .01)
    {
        float3 px_ = ddx(wpos), py_ = ddy(wpos), r1 = cross(py_, N), r2 = cross(N, px_);
        float det = dot(px_, r1);
        float3 g = sign(det) * (ddx(height) * r1 + ddy(height) * r2) * .001;
        float3 t = abs(det) * N - g;
        if (dot(t, t) > 1e-20) N = normalize(t);
    }
}
#endif
