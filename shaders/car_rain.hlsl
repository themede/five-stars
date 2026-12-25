// =============================================================================
//  car_rain.hlsl - the water on a car, laid over the paint and the glass.
//
//  Three things. Beads: they land, sit and are replaced while it rains. Runs:
//  drops that have grown too heavy and crawl down the flanks, or are driven back
//  along the car by the air, leaving a trail of small ones. And what its own
//  wheels throw: a grey film along the sills and over the tail. On the
//  windscreen all of it is gone where a blade has just been, and grows again.
//
//  Everything is laid out in the car's own metres, so it rides along. A drop
//  too small for the pixel fades into a plain wet gloss instead of crawling.
//  C++ side: src/game/CarRain.cpp.
// =============================================================================
#include "pbr.hlsli"
#include "passes.hlsli"

cbuffer CBCarRain : register(b11)
{
    row_major float4x4 gToCar;
    row_major float4x4 gCarToWorld;
    float4 gHow;        // x wetness, y rain, z spray, w 0 paint 1 glass 2 a wiper
    float4 gFlow;       // x run down, y run back, z the air's share, w seed
    float4 gBox;        // x road, y 1 = has a windscreen, z its half width, w its height
    float4 gFoot, gUp, gOut;
    float4 gArm[2];     // pivot across and up, inner and outer reach
    float4 gSweep;      // x angle at rest, y how far it turns, z s into the cycle, w s a sweep takes
    float4 gClock;      // x cycle, y s they have been going, z s since they stopped
};

struct RainOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 car  : TEXCOORD2;
    float3 cnrm : TEXCOORD3;
};

RainOut VSRain(PMVertex v)
{
    RainOut o;
    o.car  = mul(float4(v.pos, 1.0), gToCar).xyz;
    o.cnrm = mul(float4(v.nrm, 0.0), gToCar).xyz;
    float3 w = mul(float4(o.car, 1.0), gCarToWorld).xyz;
    o.nrm  = normalize(mul(float4(o.cnrm, 0.0), gCarToWorld).xyz);
    // Off the paint by what the depth buffer needs, towards the eye: a lift
    // along the normal would open the layer up at every crease.
    float3 e = gCamPos.xyz - w;
    float d = max(length(e), 1e-3);
    o.wpos = w;
    o.clip = mul(float4(w + e / d * min(0.002 + 0.0006 * d, 0.3 * d), 1.0), gViewProj);
    return o;
}

float3 hash3(float2 p)
{
    float3 q = frac(float3(p.xyx) * float3(0.1031, 0.1030, 0.0973));
    q += dot(q, q.yxz + 33.33);
    return frac((q.xxy + q.yzz) * q.zyx);
}

// A lens: xy how it leans at this point, z how much of the pixel it covers.
float3 lens(float2 d, float soft)
{
    float r = length(d);
    return float3(d, 1.0 - smoothstep(1.0 - soft, 1.0 + soft, r));
}

void over(inout float3 a, float3 b) { a.xy = lerp(a.xy, b.xy, b.z); a.z = max(a.z, b.z); }

// `p` metres on the surface, one bead at most to a cell of `size`.
float3 beads(float2 p, float size, float share, float seed, float px, float t)
{
    float2 q = p / size, c = floor(q), f = q - c - 0.5;
    float3 h = hash3(c + seed);
    // It sits for a while, joins its neighbour or runs off, and another lands.
    float age = t * (0.10 + 0.16 * h.x) + h.y * 13.0;
    float3 k = hash3(c + seed + floor(age) * 7.31);
    float grown = smoothstep(0.0, 0.08, frac(age)) * (0.7 + 0.3 * frac(age));
    float r = (0.10 + 0.19 * k.z * k.z) * grown;
    if (hash3(c.yx + floor(age) * 3.7 + seed).x > share || r < 0.01) return 0.0;
    float3 l = lens((f - (k.xy - 0.5) * 0.42) / r, clamp(px / (size * r), 0.08, 1.0));
    l.z *= saturate(1.6 - px / (size * r) * 0.8);
    return l;
}

// Drops on their way: `along` in the direction they go, `gone` how far so far.
float3 runs(float along, float across, float gone, float share, float seed, float px)
{
    const float lane = 0.034;
    float i = floor(across / lane);
    float3 h = hash3(float2(i, seed));
    float wander = 0.20 * sin(along * (17.0 + 9.0 * h.x) + h.y * 6.3) + 0.09 * sin(along * 53.0 + h.z * 6.3);
    float f = across / lane - i - 0.5 - wander;
    const float len = 0.36;
    float s = (along - gone * (0.55 + 0.9 * h.z)) / len + h.x * 5.0;
    float n = floor(s), g = s - n;                  // 1 = in front
    float3 k = hash3(float2(i + 0.5, n + seed));
    if (k.x > share) return 0.0;
    float head = 0.62 + 0.3 * k.y;
    float r = 0.15 + 0.10 * k.z;
    float2 d = float2(f / r, (g - head) * len / (lane * r * 1.5));
    float soft = clamp(px / (lane * r), 0.10, 1.0), seen = saturate(1.6 - px / (lane * r) * 0.8);
    float3 l = lens(d, soft);
    // Behind it a thin wet line, breaking up into beads.
    float tail = head - g;
    if (tail > 0.0)
    {
        float broken = smoothstep(0.35, 0.65, 0.5 + 0.5 * sin(along * 380.0 + h.y * 40.0) + (0.30 - tail) * 2.0);
        float w = r * 0.42 * saturate(1.0 - tail / head);
        float3 m = lens(float2(f / max(w, 1e-3), 0.0), clamp(px / (lane * max(w, 1e-3)), 0.15, 1.0));
        m.z *= broken * 0.8 * saturate(1.0 - tail / head);
        over(m, l);
        l = m;
    }
    l.z *= seen;
    return l;
}

// Seconds since a blade was here; large where none comes. y: smear behind it.
float2 wiped(float3 car, float3 n)
{
    float2 none = float2(1e4, 0.0);
    if (gBox.y < 0.5 || dot(n, gOut.xyz) < 0.55) return none;
    float3 d = car - gFoot.xyz;
    float2 q = float2(d.x, dot(d, gUp.xyz));
    if (abs(dot(d, gOut.xyz)) > 0.30 || q.y < -0.05 || q.y > gBox.w + 0.05) return none;
    float best = 1e4, smear = 0.0;
    [unroll] for (int i = 0; i < 2; ++i)
    {
        float2 a = q - gArm[i].xy;
        float r = length(a), s = (atan2(a.y, a.x) - gSweep.x) / gSweep.y;
        if (r < gArm[i].z || r > gArm[i].w || s < 0.0 || s > 1.0) continue;
        float up = acos(1.0 - 2.0 * s) / 6.2831853 * gSweep.w;
        float age = 1e4;
        if (gClock.x > 0.0)
        {
            float2 at = gSweep.z - float2(up, gSweep.w - up);
            at += gClock.x * (at < 0.0);
            age = min(at.x, at.y);
            if (age > gClock.y) age = 1e4;          // it had not come by yet
        }
        else age = gClock.z + min(up, gSweep.w - up);
        if (age < best)
        {
            best = age;
            float g = weatherHash(float2(floor(r * 260.0), 3.0 + (float)i));
            smear = step(0.80, g) * exp(-age * 5.0);
        }
    }
    return float2(best, smear);
}

float3 skyAt(float3 R, float lod) { return gSpecular.SampleLevel(gIblSamp, R, lod).rgb * gIblParams.y; }

float4 PSRain(RainOut i) : SV_Target
{
    float3 V = gCamPos.xyz - i.wpos;
    float dist = length(V);
    V /= max(dist, 1e-4);
    float3 N = normalize(i.nrm);
    float ndl0 = saturate(dot(N, gLightDir.xyz));

    if (gHow.w > 1.5)                               // a wiper: wet rubber and black paint
    {
        if (dot(N, V) < 0.0) N = -N;
        Surface w = makeSurface(N, i.wpos, 0.018, 0.38, 0.0, 1.0);
        float3 b = directLight(w, gLightDir.xyz, gLightColor.rgb, shadowFactor(i.wpos, N, saturate(dot(N, gLightDir.xyz))))
                 + evalIBL(w, i.wpos) + evalPunctualLights(w, i.wpos);
        return float4(applyFog(b, i.wpos), 1.0);
    }

    const bool glass = gHow.w > 0.5;
    float3 n = normalize(i.cnrm);
    if (dot(N, V) < 0.0)
    {
        if (!glass) discard;                        // the inside of a panel is dry
        N = -N;
    }

    // The way the surface lies: one pair of the car's axes, u across the flow
    // of its own weight and v up it. ax, ay: the same two in the world.
    float3 a = abs(n);
    float2 p; float3 eu, ev;
    if (a.y > 0.72)       { p = i.car.xz; eu = float3(1, 0, 0); ev = float3(0, 0, 1); }
    else if (a.x > a.z)   { p = i.car.zy; eu = float3(0, 0, 1); ev = float3(0, 1, 0); }
    else                  { p = i.car.xy; eu = float3(1, 0, 0); ev = float3(0, 1, 0); }
    const bool top = a.y > 0.72, side = !top && a.x > a.z;
    float3 wu = mul(float4(eu, 0.0), gCarToWorld).xyz, wv = mul(float4(ev, 0.0), gCarToWorld).xyz;
    float px = max(length(ddx(i.car)), length(ddy(i.car)));

    const float t = gCamPos.w, seed = gFlow.w;
    float wet = saturate(gHow.x * 1.15), rain = saturate(gHow.y);
    // Rain falls on what faces it; under the sills there is only what ran down.
    float open = saturate(n.y * 0.55 + 0.62);
    float2 wipe = glass ? wiped(i.car, n) : float2(1e4, 0.0);
    float back = 1.0 - exp(-max(wipe.x - 0.05, 0.0) * (0.12 + 0.75 * rain));

    float3 l = 0.0;
    float many = wet * open * back;
    // Wind strips the small ones off a car that is moving; the runs take over.
    over(l, beads(p, 0.0105, many * 0.75, seed + 3.0, px, t * (0.3 + rain)));
    over(l, beads(p + 0.37, 0.021, many * (0.62 - 0.25 * gFlow.z), seed + 11.0, px, t * (0.3 + rain)));
    over(l, beads(p + 0.91, 0.043, many * rain * 0.40 * (1.0 - 0.6 * gFlow.z), seed + 23.0, px, t * (0.3 + rain)));

    float run = wet * back * (0.10 + 0.60 * rain);
    if (!top)
        over(l, runs(-p.y, p.x, gFlow.x * (0.6 + rain), run * (1.0 - gFlow.z * (side ? 0.85 : 1.0)), seed + 5.0, px));
    // The air: along the flanks and the roof towards the tail, up the windscreen.
    float3 g = 0.0;
    if (gFlow.z > 0.02)
    {
        if (top)               g = runs(-p.y, p.x, gFlow.y, run * gFlow.z, seed + 9.0, px).yxz * float3(1, 1, 1);
        else if (side)         g = runs(-p.x, p.y - 0.10 * p.x, gFlow.y, run * gFlow.z, seed + 9.0, px);
        else if (n.z > 0.0)    g = runs(p.y, p.x, gFlow.y * 0.6, run * gFlow.z, seed + 9.0, px);
        if (side) g.xy = g.yx * float2(-1, 1);
        else if (top) g.xy = g.yx * float2(1, -1);
        over(l, g);
    }

    // ---- light through and off a drop ---------------------------------------
    float3 Nd = normalize(N + (wu * l.x + wv * l.y) * 0.95);
    float NoV = saturate(dot(Nd, V)) + 1e-3;
    float F = 0.03 + 0.97 * pow(1.0 - NoV, 5.0);
    float sun = shadowFactor(i.wpos, N, max(ndl0, 0.2));
    float3 add = skyAt(reflect(-V, Nd), 1.0) * F;
    if (l.z > 0.004)
    {
        Surface s = makeSurface(Nd, i.wpos, 0.0, 0.16, 0.0, 1.0);
        add += directLight(s, gLightDir.xyz, gLightColor.rgb, sun) + evalPunctualLights(s, i.wpos);
    }
    // It is a lens as well: on glass the street stands in it upside down, on
    // paint it gathers the light at the side turned from it.
    float cover;
    if (glass)
    {
        float3 T = normalize(-V - (wu * l.x + wv * l.y) * 1.5);
        add = lerp(add, add + skyAt(T, 2.0) * 0.55, 1.0);
        cover = 0.62;
    }
    else
    {
        float3 H = skyAt(N, 4.0);
        float rim = saturate(dot(normalize(float3(l.xy, 0.35)), float3(0.0, -0.80, 0.6)));
        add += H * (0.05 + 0.16 * rim * rim);
        cover = 0.34;
    }
    float ao = 1.0;
    float4 o = float4(add, cover) * l.z;            // premultiplied

    // ---- where drops are too small to see: the same water as a haze ---------
    float far = saturate(px / 0.006 - 0.6);
    if (glass)
    {
        float haze = many * far * 0.16;
        float3 c = skyAt(N, 4.0) * 0.55;
        o.rgb += c * haze * (1.0 - o.a); o.a += haze * (1.0 - o.a);
    }

    // ---- what the wheels threw ----------------------------------------------
    float h = i.car.y - gBox.x;
    float throwUp = gHow.z * saturate(1.25 - n.y * 1.4);
    if (throwUp > 0.01)
    {
        // Low on the flanks, higher behind the wheels, all over the tail.
        float tail = saturate(-n.z), high = lerp(0.30, 0.85, tail) + 0.12 * skyNoise(float2(i.car.z * 2.3, seed));
        float film = exp(-pow(max(h - 0.12, 0.0) / high, 2.0));
        // Torn into streaks by the air, and rinsed in lines by the rain.
        float streak = skyNoise(float2(p.x * 3.0 + seed, h * 46.0 + p.x * 4.0)) * 0.6 + skyNoise(float2(p.x * 42.0, h * 3.0 + seed)) * 0.4;
        float spots = step(0.55, hash3(floor(p / 0.012) + seed).x) * saturate(1.5 - px / 0.006);
        film *= lerp(0.45, 1.0, streak) * (0.80 + 0.35 * spots);
        float f = saturate(film * throwUp * (glass ? 0.35 : 0.62));
        Surface d = makeSurface(N, i.wpos, float3(0.150, 0.142, 0.130), 0.55, 0.0, ao);
        float3 c = directLight(d, gLightDir.xyz, gLightColor.rgb, sun) + evalIBL(d, i.wpos) + evalPunctualLights(d, i.wpos);
        // Under the drops: they were there last.
        o.rgb += c * f * (1.0 - o.a); o.a += f * (1.0 - o.a);
    }
    // The blade leaves a few fine lines that dry in a blink.
    o.rgb += skyAt(N, 3.0) * wipe.y * 0.16; o.a = saturate(o.a + wipe.y * 0.18);

    if (o.a < 0.004) discard;
    return float4(applyFog(o.rgb / o.a, i.wpos), o.a);
}
