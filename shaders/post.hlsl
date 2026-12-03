// =============================================================================
//  post.hlsl - the HDR back end.
//
//  Everything before this file writes linear radiance into an RGBA16F target
//  and never clamps. This file turns that into pixels:
//
//      MSAA resolve -> metering -> eye adaptation -> bloom -> tone map -> sRGB
//
//  Every pass is a full screen triangle generated from SV_VertexID, so no
//  vertex or index buffer is ever bound.
// =============================================================================

// gTexel is "one texel of whatever this pass steps across" - for most passes
// that is the source texture, for the metering pass it is the destination.
cbuffer CBPost : register(b4)
{
    float2 gTexel;
    float  gBloomStrength;
    float  gBloomThreshold;

    float  gBloomKnee;
    float  gDeltaTime;
    float  gAdaptUp;
    float  gAdaptDown;

    float  gMinLogLum;
    float  gMaxLogLum;
    float  gExposureComp;    // EV offset on top of the metered value
    float  gManualEV;        // used when auto exposure is off

    float  gAutoExposure;    // 0 or 1
    float  gTonemapper;      // 0 ACES, 1 Hable, 2 Reinhard, 3 none
    float  gDither;          // 0 or 1
    float  gLumTopMip;       // the 1x1 mip of the metering pyramid

    float  gMiddleGrey;      // where the metered average is placed
    float  gMinExposure;
    float  gMaxExposure;
    float  gSceneEV;         // lighting/weather hint, stops on top of gExposureComp
};

Texture2D           gSrc   : register(t0);
Texture2DMS<float4> gSrcMS : register(t1);
Texture2D           gBloom : register(t2);
Texture2D           gLum   : register(t3);
Texture2D           gAdapt : register(t4);

// s0 belongs to the shadow map comparison sampler, so post keeps clear of it.
SamplerState gLinear : register(s1);

// rgb world normal, a view depth - the same buffer the AO pass reads.
Texture2D gGeometry : register(t5);

cbuffer CBCamera : register(b9)
{
    row_major float4x4 gPrevViewProj;
    row_major float4x4 gCurViewProj;
    float4 gCamRay0;      // xyz camera forward, w focus distance
    float4 gCamRayX;      // xyz camera right,   w focus range
    float4 gCamRayY;      // xyz camera up,      w max CoC radius (uv)
    float4 gCamPosT;      // xyz camera position, w motion blur strength
    float4 gGrade;        // x contrast, y saturation, z grain, w aspect
    float4 gGrade2;       // x elapsed time
    float4 gSsr;          // x max roughness, y thickness, z first step, w intensity
    float4 gTaa;          // xy this frame's jitter in uv, z history feedback, w frame number
    float4 gLens;         // x sharpening, y vignette, z near blur scale, w 1 = velocity is bound
};

// Last frame's resolved image, in the same linear radiance the scene is in.
Texture2D gHistory : register(t6);

// How far every pixel moved since last frame, in uv. Eight or more means nobody
// wrote it (the sky, a program that does not), and the depth answers instead.
Texture2D gVelocity : register(t7);

struct VSOut
{
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD0;
};

VSOut VSFullscreen(uint vid : SV_VertexID)
{
    VSOut o;
    float2 p = float2((vid << 1) & 2, vid & 2);        // (0,0) (2,0) (0,2)
    o.uv   = p;
    o.clip = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    return o;
}

float luma(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }

// ============================================================== resolve =====
// A plain box resolve averages radiance, so one blown sample drags the whole
// pixel to white and the antialiasing of that edge is gone. Weighting each
// sample by 1/(1+luma) averages in roughly tone mapped space instead, which is
// what keeps edges against the sun or a specular highlight smooth.
float4 PSResolve(VSOut i) : SV_Target
{
    uint w, h, samples;
    gSrcMS.GetDimensions(w, h, samples);
    int2 px = int2(i.clip.xy);

    float3 sum  = 0.0;
    float  wsum = 0.0;
    float  refl = -2.0;
    for (uint s = 0; s < samples; ++s)
    {
        float4 raw = gSrcMS.Load(px, s);
        float3 v = max(raw.rgb, 0.0);
        float  k = 1.0 / (1.0 + luma(v));
        sum  += v * k;
        wsum += k;
        // Roughness and metal are packed by sign, so an average of two samples
        // is a surface that is neither. The duller one wins.
        refl = max(refl, raw.a);
    }
    return float4(sum / max(wsum, 1e-5), refl);
}

// ============================================================== metering ====
// Log luminance, so averaging it through the mip chain gives a geometric mean -
// the measure that does not let a single lamp decide the exposure of a room.
float4 PSLuminance(VSOut i) : SV_Target
{
    float2 o = gTexel * 0.25;      // spread the taps over the destination texel
    float3 c = gSrc.SampleLevel(gLinear, i.uv + float2(-o.x, -o.y), 0).rgb
             + gSrc.SampleLevel(gLinear, i.uv + float2( o.x, -o.y), 0).rgb
             + gSrc.SampleLevel(gLinear, i.uv + float2(-o.x,  o.y), 0).rgb
             + gSrc.SampleLevel(gLinear, i.uv + float2( o.x,  o.y), 0).rgb;

    float l = clamp(log2(max(luma(c * 0.25), 1e-5)), gMinLogLum, gMaxLogLum);

    // Weighted, the way a camera meters. The middle and the lower half of the
    // frame are what the picture is of; the sky is what makes an unweighted
    // meter close the iris and turn the person in front of it into a cutout.
    float2 q = (i.uv - float2(0.5, 0.56)) * float2(1.25, 1.5);
    float w = exp(-dot(q, q) * 1.6) + 0.10;
    float z = gGeometry.SampleLevel(gLinear, i.uv, 0).w;
    if (z <= 0.0) w *= 0.18;
    return float4(l * w, w, 0.0, 0.0);
}

// Adaptation runs in log space - that is what makes the eye take the same time
// to cross one stop whether the scene is dim or bright. One 1x1 pixel, ping
// ponged against the previous frame.
float4 PSAdapt(VSOut i) : SV_Target
{
    float2 m = gLum.SampleLevel(gLinear, float2(0.5, 0.5), gLumTopMip).rg;
    float target = clamp(m.r / max(m.g, 1e-4), gMinLogLum, gMaxLogLum);

    float prev = gAdapt.Load(int3(0, 0, 0)).r;
    if (!isfinite(prev)) prev = target;

    float rate = (target > prev) ? gAdaptUp : gAdaptDown;
    float k = 1.0 - exp(-max(rate, 0.0) * max(gDeltaTime, 0.0));
    return prev + (target - prev) * saturate(k);
}

float exposureFromLogLum(float logLum)
{
    // Auto: put the metered average on middle grey. Manual: camera style EV,
    // where +1 halves the light that reaches the sensor. sceneEV is the
    // weather/clock hint (snow, wet night) and is clamped with the rest so a
    // void night sky cannot open the iris without a ceiling.
    // The eye does not adapt all the way: a night stays darker than a day and a
    // snow field stays brighter. The meter is pulled part of the way towards the
    // brightness of an ordinary daylight street before it is believed.
    logLum = lerp(logLum, -1.6, 0.22);
    float autoExp   = gMiddleGrey / max(exp2(logLum), 1e-5);
    float manualExp = exp2(-gManualEV);
    float e = lerp(manualExp, autoExp, saturate(gAutoExposure))
            * exp2(gExposureComp + gSceneEV);
    float lo = max(gMinExposure, 1e-4);
    float hi = max(gMaxExposure, lo);
    return clamp(e, lo, hi);
}

float sceneExposure()
{
    return exposureFromLogLum(gAdapt.Load(int3(0, 0, 0)).r);
}

// ================================================================= bloom ====
// 13 tap downsample from Jimenez, "Next Generation Post Processing" - five
// overlapping 2x2 groups, which is what stops the pyramid from pulsing when
// the camera moves by half a texel.
void tap13(float2 uv, float2 t, out float3 g[5])
{
    float3 a  = gSrc.SampleLevel(gLinear, uv + float2(-2, -2) * t, 0).rgb;
    float3 b  = gSrc.SampleLevel(gLinear, uv + float2( 0, -2) * t, 0).rgb;
    float3 c  = gSrc.SampleLevel(gLinear, uv + float2( 2, -2) * t, 0).rgb;
    float3 d  = gSrc.SampleLevel(gLinear, uv + float2(-2,  0) * t, 0).rgb;
    float3 e  = gSrc.SampleLevel(gLinear, uv,                      0).rgb;
    float3 f  = gSrc.SampleLevel(gLinear, uv + float2( 2,  0) * t, 0).rgb;
    float3 g0 = gSrc.SampleLevel(gLinear, uv + float2(-2,  2) * t, 0).rgb;
    float3 h  = gSrc.SampleLevel(gLinear, uv + float2( 0,  2) * t, 0).rgb;
    float3 q  = gSrc.SampleLevel(gLinear, uv + float2( 2,  2) * t, 0).rgb;
    float3 j  = gSrc.SampleLevel(gLinear, uv + float2(-1, -1) * t, 0).rgb;
    float3 k  = gSrc.SampleLevel(gLinear, uv + float2( 1, -1) * t, 0).rgb;
    float3 l  = gSrc.SampleLevel(gLinear, uv + float2(-1,  1) * t, 0).rgb;
    float3 m  = gSrc.SampleLevel(gLinear, uv + float2( 1,  1) * t, 0).rgb;

    g[0] = (a + b + d  + e) * 0.25;
    g[1] = (b + c + e  + f) * 0.25;
    g[2] = (d + e + g0 + h) * 0.25;
    g[3] = (e + f + h  + q) * 0.25;
    g[4] = (j + k + l  + m) * 0.25;
}

// Karis average: weight each group by 1/(1+luma) before combining. Without it a
// single pixel highlight - a tracer, a specular glint - survives the whole
// pyramid and flickers as a fat blob.
float3 downsampleKaris(float2 uv, float2 t)
{
    float3 g[5];
    tap13(uv, t, g);
    const float base[5] = { 0.125, 0.125, 0.125, 0.125, 0.5 };

    float3 sum  = 0.0;
    float  wsum = 0.0;
    [unroll] for (int n = 0; n < 5; ++n)
    {
        float w = base[n] / (1.0 + luma(g[n]));
        sum  += g[n] * w;
        wsum += w;
    }
    return sum / max(wsum, 1e-5);
}

float3 downsample(float2 uv, float2 t)
{
    float3 g[5];
    tap13(uv, t, g);
    return (g[0] + g[1] + g[2] + g[3]) * 0.125 + g[4] * 0.5;
}

// Soft knee threshold: a hard cut makes bloom pop on and off as a surface
// crosses it, the knee fades it in over about a stop.
float3 prefilter(float3 c)
{
    float br   = max(c.r, max(c.g, c.b));
    float knee = gBloomThreshold * gBloomKnee + 1e-5;
    float soft = clamp(br - gBloomThreshold + knee, 0.0, 2.0 * knee);
    soft = soft * soft / (4.0 * knee);
    return c * (max(soft, br - gBloomThreshold) / max(br, 1e-5));
}

// Exposure is applied here rather than in the composite, so the threshold is a
// number of stops above white on screen instead of a raw radiance. Without that
// the same bloom setting would mean something different in every lighting
// condition, and the composite compensates by not exposing the bloom again.
float4 PSBloomPrefilter(VSOut i) : SV_Target
{
    float3 c = max(downsampleKaris(i.uv, gTexel), 0.0) * sceneExposure();
    return float4(prefilter(c), 1.0);
}

float4 PSBloomDown(VSOut i) : SV_Target
{
    return float4(max(downsample(i.uv, gTexel), 0.0), 1.0);
}

// 3x3 tent on the way back up, blended additively onto the larger level. Doing
// the blur during the upsample instead of as a separate gaussian is what gives
// the wide, soft falloff for the cost of nine taps.
float4 PSBloomUp(VSOut i) : SV_Target
{
    float2 t = gTexel;
    float3 s = gSrc.SampleLevel(gLinear, i.uv + float2(-t.x, -t.y), 0).rgb * 1.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2( 0.0, -t.y), 0).rgb * 2.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2( t.x, -t.y), 0).rgb * 1.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2(-t.x,  0.0), 0).rgb * 2.0;
    s += gSrc.SampleLevel(gLinear, i.uv,                      0).rgb * 4.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2( t.x,  0.0), 0).rgb * 2.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2(-t.x,  t.y), 0).rgb * 1.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2( 0.0,  t.y), 0).rgb * 2.0;
    s += gSrc.SampleLevel(gLinear, i.uv + float2( t.x,  t.y), 0).rgb * 1.0;
    return float4(max(s * (1.0 / 16.0), 0.0), 1.0);
}

// ============================================================= tone maps ====
// Stephen Hill's fit of the ACES RRT+ODT. Its real value is not the shoulder
// but the hue path: bright saturated colours desaturate towards white the way
// film does, instead of clipping one channel at a time and turning neon.
static const float3x3 kACESIn = {
    0.59719, 0.35458, 0.04823,
    0.07600, 0.90834, 0.01566,
    0.02840, 0.13383, 0.83777
};
static const float3x3 kACESOut = {
     1.60475, -0.53108, -0.07367,
    -0.10208,  1.10813, -0.00605,
    -0.00327, -0.07276,  1.07602
};

float3 tonemapACES(float3 c)
{
    c = mul(kACESIn, c);
    float3 a = c * (c + 0.0245786) - 0.000090537;
    float3 b = c * (0.983729 * c + 0.4329510) + 0.238081;
    c = a / b;
    return saturate(mul(kACESOut, c));
}

float3 hableCurve(float3 x)
{
    const float A = 0.15, B = 0.50, C = 0.10, D = 0.20, E = 0.02, F = 0.30;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}

float3 tonemapHable(float3 c)
{
    return hableCurve(c * 2.0) / hableCurve(float3(11.2, 11.2, 11.2));
}

float3 tonemapReinhard(float3 c)
{
    const float W = 4.0;                      // white point, in stops above grey
    return (c * (1.0 + c / (W * W))) / (1.0 + c);
}

// The default. Two things ACES does that this scene cannot afford: it crushes
// the bottom stop and a half, where a street's shade lives, and it pushes
// saturated reds and greens outwards before it bends them.
//
// The curve is a plain contrast/shoulder rational, pinned so that middle grey
// comes out where it went in. It runs on channels that have first been pulled a
// little towards each other and are pushed most of the way back afterwards:
// that is what takes a bright colour towards white along its own hue instead of
// letting one channel clip and turn it neon.
float3 tonemapNatural(float3 c)
{
    const float k = 0.075;                            // how far channels mix
    float3 m = c * (1.0 - 2.0 * k) + (c.gbr + c.brg) * k;

    const float a = 1.22, d = 0.975, hdrMax = 18.0, midIn = 0.18, midOut = 0.18;
    const float ma = pow(midIn, a), mad = pow(midIn, a * d);
    const float ha = pow(hdrMax, a), had = pow(hdrMax, a * d);
    const float b = (-ma + ha * midOut) / ((had - mad) * midOut);
    const float e = (had * ma - ha * mad * midOut) / ((had - mad) * midOut);
    float3 x = pow(max(m, 1e-6), a);
    float3 y = x / (pow(x, d) * b + e);

    const float o = 0.058;                            // and how far back
    const float det = 1.0 - 3.0 * o;
    float3 r = (y * (1.0 - o) - (y.gbr + y.brg) * o) / det;
    // Out of gamut after the push back: towards grey, not clipped per channel.
    float g = luma(r);
    float lo = min(r.r, min(r.g, r.b));
    if (lo < 0.0) r = g + (r - g) * saturate(g / max(g - lo, 1e-5));
    return saturate(r);
}

// ============================================================== display =====
float3 linearToSrgb(float3 c)
{
    c = saturate(c);
    float3 lo = c * 12.92;
    float3 hi = 1.055 * pow(max(c, 1e-6), 1.0 / 2.4) - 0.055;
    return lerp(hi, lo, step(c, 0.0031308));
}

float ign(float2 p)     // interleaved gradient noise
{
    return frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715))));
}

// Two uniform samples summed give a triangular distribution, the one that
// removes banding without adding visible grain. Needed because the dark end of
// a tone curve lands several output codes apart in an 8 bit buffer.
float3 ditherTriangle(float2 pix)
{
    float r0 = ign(pix);
    float r1 = ign(pix + 17.37);
    return ((r0 + r1) - 1.0) / 255.0;
}

// Grading in LINEAR light, before the tone curve. Doing it afterwards, on the
// display values, is what makes a graded image look like a filtered photograph:
// the curve has already decided the contrast and grading then fights it.
float3 grade(float3 c)
{
    // Contrast pivots on middle grey, in log2, so raising it opens the shadows
    // and closes the highlights symmetrically instead of just scaling.
    const float pivot = 0.18;
    c = max(c, 1e-6);
    c = exp2((log2(c / pivot)) * gGrade.x) * pivot;

    float l = luma(c);
    c = max(lerp(l.xxx, c, gGrade.y), 0.0);
    return c;
}

// Grain that grows in the shadows. Real film grain does the opposite in the
// highlights, but on a screen it is the dark end that shows banding and flat
// gradients, and that is where a little noise buys the most.
float3 filmGrain(float2 uv, float2 pix)
{
    float n = ign(pix + frac(gGrade2.x) * 137.0) - 0.5;
    return n.xxx;
}

// Contrast adaptive sharpening: what TAA softened is given back, but only up to
// what the neighbourhood already holds, so an edge never grows a halo. Worked in
// 1/(1+luma) space, or one specular pixel decides for all its neighbours.
float3 fetchScene(float2 uv)
{
    float3 c = max(gSrc.SampleLevel(gLinear, uv, 0).rgb, 0.0);
    return c / (1.0 + luma(c));
}

float3 sharpenedScene(float2 uv)
{
    float3 c = fetchScene(uv);
    if (gLens.x > 0.001)
    {
        float3 n = fetchScene(uv + float2(0, -gTexel.y));
        float3 s = fetchScene(uv + float2(0,  gTexel.y));
        float3 w = fetchScene(uv + float2(-gTexel.x, 0));
        float3 e = fetchScene(uv + float2( gTexel.x, 0));
        float3 mn = min(c, min(min(n, s), min(w, e)));
        float3 mx = max(c, max(max(n, s), max(w, e)));
        float3 amp = sqrt(saturate(min(mn, 1.0 - mx) / max(mx, 1e-4)));
        float  k = -0.20 * gLens.x * amp.g;
        c = max((c + (n + s + w + e) * k) / (1.0 + 4.0 * k), 0.0);
        c = clamp(c, mn * 0.85, mx * 1.05);
    }
    return c / max(1.0 - luma(c), 1e-3);
}

float4 PSComposite(VSOut i) : SV_Target
{
    float3 scene = sharpenedScene(i.uv) * sceneExposure();
    float3 bloom = max(gBloom.SampleLevel(gLinear, i.uv, 0).rgb, 0.0);

    // A lens adds the scattered highlight; it does not crossfade the picture
    // toward the blur. A mix spends the strength darkening midtones. Both
    // sides are already exposed, and the meter absorbs the extra halo.
    float3 c = scene + bloom * saturate(gBloomStrength);

    // A lens passes a little less at its corners. A fifth of a stop, not a frame.
    float2 vq = (i.uv - 0.5) * float2(1.0, 0.8);
    c *= 1.0 - gLens.y * smoothstep(0.10, 0.62, dot(vq, vq) * 2.0);

    c = grade(c);

    int op = (int)gTonemapper;
    if      (op == 0) c = tonemapACES(c);
    else if (op == 1) c = tonemapHable(c);
    else if (op == 2) c = tonemapReinhard(c);
    else if (op == 4) c = tonemapNatural(c);

    c = linearToSrgb(c);
    c += filmGrain(i.uv, i.clip.xy) * gGrade.z;
    c += ditherTriangle(i.clip.xy) * gDither;
    return float4(c, 1.0);
}

// =============================================================================
//  Camera effects. Both of these are the difference between "a render" and
//  "footage": a real lens focuses at one distance and a real shutter is open
//  for a finite time, and the eye reads the absence of either as synthetic.
// =============================================================================

float3 rayThroughPixel(float2 uv)
{
    float2 ndc = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    return gCamRay0.xyz + gCamRayX.xyz * ndc.x + gCamRayY.xyz * ndc.y;
}


// =============================================================================
//  Temporal antialiasing.
//
//  The projection is nudged by a sub-pixel offset every frame, so across a few
//  frames a pixel gets sampled all over its own area; this pass adds those
//  samples up. All of the difficulty is that the previous frame was taken from
//  a different camera, so its pixels have to be found again - and where they
//  cannot be found honestly, trusted less.
//
//  It is also the only thing in the engine that touches specular shimmer. MSAA
//  antialiases geometry edges and is blind to a highlight crawling along a wet
//  kerb, because that happens inside a single triangle.
// =============================================================================

// YCoCg for the clamp below. The clamp is an axis aligned box, and a box in RGB
// is a poor fit for the set of colours a neighbourhood actually holds; in YCoCg
// the luma axis carries most of the variation and the box hugs it.
float3 rgbToYCoCg(float3 c)
{
    return float3( 0.25 * c.r + 0.5 * c.g + 0.25 * c.b,
                   0.50 * c.r             - 0.50 * c.b,
                  -0.25 * c.r + 0.5 * c.g - 0.25 * c.b);
}
float3 yCoCgToRgb(float3 c)
{
    return float3(c.x + c.y - c.z, c.x + c.z, c.x - c.y - c.z);
}

// Clip, not clamp. Moving the history along the line towards the current colour
// keeps its hue; clamping each channel separately invents a colour that was in
// neither frame, which on a coloured light reads as a fringe.
float3 clipToBox(float3 mn, float3 mx, float3 hist)
{
    float3 centre = 0.5 * (mx + mn);
    float3 extent = 0.5 * (mx - mn) + 1e-5;
    float3 v = hist - centre;
    float3 unit = abs(v / extent);
    float  ma = max(unit.x, max(unit.y, unit.z));
    return (ma > 1.0) ? centre + v / ma : hist;
}

// Bilinear is what makes TAA look soft: every frame the history is resampled at
// a fractional offset and blurred a little, and that blur compounds. Catmull-Rom
// resamples with an overshoot that undoes most of it - five bilinear taps
// standing in for the usual nine, which is the standard trick.
float3 sampleHistory(float2 uv, float2 texel)
{
    float2 res = 1.0 / texel;
    float2 pos = uv * res;
    float2 centre = floor(pos - 0.5) + 0.5;
    float2 f = pos - centre;

    float2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
    float2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
    float2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
    float2 w3 = f * f * (-0.5 + 0.5 * f);

    float2 w12 = w1 + w2;
    float2 uv0  = (centre - 1.0) * texel;
    float2 uv12 = (centre + w2 / w12) * texel;
    float2 uv3  = (centre + 2.0) * texel;

    float3 r = 0.0;
    r += gHistory.SampleLevel(gLinear, float2(uv12.x, uv0.y ), 0).rgb * (w12.x * w0.y);
    r += gHistory.SampleLevel(gLinear, float2(uv0.x,  uv12.y), 0).rgb * (w0.x  * w12.y);
    r += gHistory.SampleLevel(gLinear, float2(uv12.x, uv12.y), 0).rgb * (w12.x * w12.y);
    r += gHistory.SampleLevel(gLinear, float2(uv3.x,  uv12.y), 0).rgb * (w3.x  * w12.y);
    r += gHistory.SampleLevel(gLinear, float2(uv12.x, uv3.y ), 0).rgb * (w12.x * w3.y);
    return max(r, 0.0);
}

// Where this pixel was last frame, in uv. The velocity of the NEAREST surface
// in the 3x3 around it: an antialiased edge belongs to the thing in front, and
// taking the background's motion there is what leaves a torn outline behind a
// walking person.
float2 motionAt(float2 uv, int2 px)
{
    float bestZ = 1e9;
    int2 best = px;
    [unroll] for (int y = -1; y <= 1; ++y)
    [unroll] for (int x = -1; x <= 1; ++x)
    {
        float z = gGeometry.Load(int3(px + int2(x, y), 0)).w;
        if (z > 0.0 && z < bestZ) { bestZ = z; best = px + int2(x, y); }
    }
    if (gLens.w > 0.5)
    {
        float2 v = gVelocity.Load(int3(best, 0)).rg;
        if (v.x < 4.0) return v;
    }
    // The sky has no depth written, so it is reprojected at a long distance
    // rather than skipped: it does not move in the world but it certainly moves
    // on the screen, and a camera turning is when there is most to fix.
    float depth = bestZ < 1e8 ? bestZ : 5000.0;
    float3 world = gCamPosT.xyz + rayThroughPixel(uv) * depth;
    float4 prev = mul(float4(world, 1.0), gPrevViewProj);
    if (prev.w <= 1e-5) return float2(4.0, 4.0);
    float2 pndc = prev.xy / prev.w;
    return uv - float2(pndc.x * 0.5 + 0.5, 0.5 - pndc.y * 0.5);
}

float4 PSTaa(VSOut i) : SV_Target
{
    int2 px = int2(i.clip.xy);
    float4 src = gSrc.Load(int3(px, 0));
    float3 here = src.rgb;
    float feedback = gTaa.z;
    if (feedback <= 0.0) return src;

    float2 motion = motionAt(i.uv, px);
    float2 puv = i.uv - motion;
    // Off the edge of last frame means there IS no history here, which is not
    // the same as a history of black.
    if (any(puv < 0.0) || any(puv > 1.0)) return src;

    // The 3x3 neighbourhood of THIS frame is the only evidence available about
    // what this pixel is allowed to be. Anything the history claims outside
    // that range is a ghost - something that moved, or something that was
    // hidden last frame and is not now - and gets pulled back inside.
    float3 c = rgbToYCoCg(here);
    float3 mn = c, mx = c;
    float3 m1 = c, m2 = c * c;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            if (x == 0 && y == 0) continue;
            float3 n = rgbToYCoCg(gSrc.Load(int3(px + int2(x, y), 0)).rgb);
            mn = min(mn, n);
            mx = max(mx, n);
            m1 += n;
            m2 += n * n;
        }
    }

    // Variance clipping rather than the raw min and max. The extremes of nine
    // samples are a box far larger than the colours actually present, so a
    // strict min/max clamp lets ghosts through; and on a nearly still silhouette
    // it is the opposite problem - one odd neighbour widens the box and the
    // history stops being corrected at all. Mean plus a standard deviation or
    // so describes the same neighbourhood much more tightly - and the faster the
    // thing moves, the tighter it has to be.
    float travel = length(motion / gTexel);
    float gamma = lerp(1.35, 0.85, saturate(travel * 0.10));
    float3 mu = m1 / 9.0;
    float3 sigma = sqrt(max(m2 / 9.0 - mu * mu, 0.0));
    float3 lo = max(mu - gamma * sigma, mn);
    float3 hi = min(mu + gamma * sigma, mx);

    float3 raw = rgbToYCoCg(sampleHistory(puv, gTexel));
    float3 clipped = clipToBox(lo, hi, raw);
    float3 hist = max(yCoCgToRgb(clipped), 0.0);

    // How far the clip had to pull says how wrong the history was. A history
    // that agrees is kept for longer, which is what settles foliage and fine
    // wire; one that did not is let go at once.
    float pulled = length(raw - clipped) / max(0.10 + raw.x, 1e-3);
    feedback = lerp(feedback, feedback * 0.82, saturate(pulled * 1.5));
    feedback *= saturate(1.0 - travel * 0.004);

    // Weighted in inverse luma (Karis). Without it a single very bright sample
    // dominates the average and flickers: the arithmetic mean of HDR values is
    // not what the eye averages, and one firefly survives eight frames of it.
    float wc = (1.0 - feedback) / (1.0 + luma(here));
    float wh = feedback / (1.0 + luma(hist));
    return float4((here * wc + hist * wh) / max(wc + wh, 1e-5), src.a);
}

// --------------------------------------------------------- motion blur ------
// Along the velocity the prepass wrote, so a car crossing the frame streaks and
// the player the camera is tracking does not. Two things keep it from reading as
// a smear: nothing that moved less than a pixel and a half is touched - a camera
// breathing at rest is not a shutter - and a tap only counts if what it landed
// on is moving too, or lies behind.
#define MB_TAPS 10

float4 PSMotionBlur(VSOut i) : SV_Target
{
    int2 px = int2(i.clip.xy);
    float4 here = gSrc.Load(int3(px, 0));
    float2 size = 1.0 / gTexel;

    float2 vel = motionAt(i.uv, px);
    if (abs(vel.x) > 3.0) return here;
    vel *= gCamPosT.w;
    float len = length(vel * size);
    if (len < 1.5) return here;
    float keep = saturate((len - 1.5) / 2.0);
    vel *= min(len, 26.0) / len;

    float z0 = gGeometry.Load(int3(px, 0)).w;
    if (z0 <= 0.0) z0 = 1e5;
    float jitter = ign(i.clip.xy) - 0.5;
    float3 sum = here.rgb;
    float  wsum = 1.0;
    [unroll] for (int s = 0; s < MB_TAPS; ++s)
    {
        float t = ((float)s + 0.5 + jitter) / (float)MB_TAPS - 0.5;
        float2 suv = i.uv + vel * t;
        float4 g = gGeometry.SampleLevel(gLinear, suv, 0);
        float z = g.w > 0.0 ? g.w : 1e5;
        float w = 1.0;
        if (z < z0 - 0.4 && gLens.w > 0.5)
        {
            // In front of us: it may smear over us only if it moves itself.
            float2 v = gVelocity.SampleLevel(gLinear, suv, 0).rg;
            w = (v.x < 4.0) ? saturate(length(v * size * gCamPosT.w) / max(len, 1.0)) : 1.0;
        }
        sum  += gSrc.SampleLevel(gLinear, suv, 0).rgb * w;
        wsum += w;
    }
    return float4(lerp(here.rgb, sum / wsum, keep), here.a);
}

// ------------------------------------------------------ depth of field ------
// A thin lens, near enough: in focus over a generous band around the focal
// plane, softening behind it and - more slowly - in front of it. The gather is a
// golden angle spiral, dense enough for its radius that no tap shows as a tap;
// sixteen scattered points over a forty pixel disc is how a traffic light became
// a burst of sparks hanging in the air.
float cocFor(float viewZ)
{
    float focus = gCamRay0.w;
    float range = max(gCamRayX.w, 0.01);
    if (viewZ <= 0.0) viewZ = focus + range * 3.0;          // sky sits at infinity
    float d = viewZ - focus;
    float t = d >= 0.0 ? saturate((d - range * 0.20) / (range * 1.3))
                       : saturate((-d - focus * 0.45) / max(focus * 0.55, 0.05)) * gLens.z;
    return t * t * (3.0 - 2.0 * t) * gCamRayY.w;
}

float4 gatherDof(float2 uv, float centreZ, float radius, int taps)
{
    float aspect = gGrade.w;
    float4 sum = 0.0;
    float  wsum = 0.0;
    for (int t = 0; t < taps; ++t)
    {
        float r = sqrt(((float)t + 0.5) / (float)taps);
        float a = (float)t * 2.39996323;
        float2 off = float2(cos(a), sin(a) * aspect) * r * radius;
        float2 suv = uv + off;
        float  z = gGeometry.SampleLevel(gLinear, suv, 0).w;
        float  coc = cocFor(z);
        // A tap reaches us if its own circle is as wide as the distance to us.
        // What lies behind us is held to our own circle as well, or the sharp
        // edge of a shoulder bleeds into the street behind it.
        bool behind = (z <= 0.0) || (centreZ > 0.0 && z > centreZ + 0.25);
        float reach = behind ? min(coc, max(radius, 1e-5)) : coc;
        float w = saturate((reach - r * radius) / max(radius * 0.25, 1e-5) + 1.0);
        float3 c = gSrc.SampleLevel(gLinear, suv, 0).rgb;
        // Firefly weight: a highlight blooms into a disc, not into a dotted one.
        w *= 1.0 / (1.0 + luma(c) * 0.15);
        sum.rgb += c * w;
        wsum += w;
    }
    return float4(sum.rgb / max(wsum, 1e-4), 1.0);
}

float4 PSDepthOfField(VSOut i) : SV_Target
{
    int2 px = int2(i.clip.xy);
    float4 here = gSrc.Load(int3(px, 0));
    float centreZ = gGeometry.Load(int3(px, 0)).w;
    float coc = cocFor(centreZ);
    // A circle in pixels, measured across the width.
    float pixels = coc / gTexel.x;
    if (pixels < 0.6) return here;
    float4 c;
    if (pixels < 4.0) c = gatherDof(i.uv, centreZ, coc, 18);
    else              c = gatherDof(i.uv, centreZ, coc, 56);
    return float4(lerp(here.rgb, c.rgb, saturate((pixels - 0.6) / 0.8)), here.a);
}

// =============================================================================
//  Screen space reflections.
//
//  The scene already contains every reflection it needs - a lamp, a neon sign,
//  a person - it just has them in the wrong place. SSR marches a reflected ray
//  through the depth buffer and, where it finds the surface the ray would have
//  hit, borrows that pixel. Cheap, and completely bounded by what is on screen:
//  anything outside the frame, behind the camera, or hidden behind something
//  else simply has no reflection, which is the honest limit of the technique.
//
//  What a pixel reflects comes from the SCENE pass, in the alpha channel of the
//  colour itself, and not from the prepass: the prepass draws with whatever
//  material the last draw of the previous frame left behind, and dry cobbles
//  that inherited a pane of glass mirrored the whole square.
//
//  It runs before TAA, so the ray may be jittered inside the surface's lobe and
//  the accumulation does the averaging - which is also what blurs a reflection
//  on a surface that is not a mirror.
// =============================================================================
#define SSR_STEPS 32

// Same pack as shaders/common.hlsli. post.hlsl does not include that file
// (its constant buffers are its own), so the decode lives here too.
void unpackRoughMetal(float packed, out float roughness, out float metallic)
{
    if (packed < 0.0)
    {
        roughness = saturate(-packed - 1.0);
        metallic  = 1.0;
    }
    else
    {
        roughness = saturate(packed);
        metallic  = 0.0;
    }
}

float3 octDecodeP(float2 e)
{
    float3 n = float3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

float2 uvOfWorld(float3 worldPos)
{
    float4 clip = mul(float4(worldPos, 1.0), gCurViewProj);
    float2 ndc = clip.xy / max(clip.w, 1e-6);
    return float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
}

float4 PSReflections(VSOut i) : SV_Target
{
    int2 px = int2(i.clip.xy);
    float4 src = gSrc.Load(int3(px, 0));
    float3 scene = src.rgb;

    float4 g = gGeometry.Load(int3(px, 0));
    float viewZ = g.a;
    if (viewZ <= 0.0) return src;            // sky reflects nothing

    // Rough surfaces would need a prefiltered, many tap gather to look like
    // anything but noise, and the IBL already gives them a believable blurred
    // sky. SSR earns its cost only on the smooth end.
    float roughness, metallic;
    unpackRoughMetal(src.a, roughness, metallic);
    // Metals stay worth a ray a bit past the dielectric cut.
    float cut = lerp(gSsr.x, max(gSsr.x, 0.45), metallic);
    if (roughness > cut) return src;

    float3 N = octDecodeP(g.rg);
    float3 P = gCamPosT.xyz + rayThroughPixel(i.uv) * viewZ;
    float3 V = normalize(gCamPosT.xyz - P);

    // One ray per frame inside the lobe; TAA is the average.
    float n1 = ign(i.clip.xy + gTaa.w * 5.588238);
    float n2 = frac(n1 * 7.31 + gTaa.w * 0.618034);
    float alpha = roughness * roughness;
    float3 up = abs(N.y) < 0.9 ? float3(0, 1, 0) : float3(1, 0, 0);
    float3 tx = normalize(cross(up, N));
    float3 ty = cross(N, tx);
    float spread = alpha * 0.55 * sqrt(n1);
    float3 H = normalize(N + (tx * cos(n2 * 6.2831853) + ty * sin(n2 * 6.2831853)) * spread);
    float3 R = reflect(-V, H);
    if (dot(R, N) < 0.02) R = reflect(-V, N);

    // A ray heading back towards the camera can only hit things already in
    // front of the surface, so it is pure cost.
    float towards = dot(R, gCamRay0.xyz);
    if (towards < -0.15) return src;

    // Start off the surface, then grow the step geometrically: fine where the
    // contact reflection lives and coarse out at the far end, which is where a
    // fixed stride spends all its samples for nothing.
    float  step = gSsr.z;
    float3 pos  = P + N * (0.02 + viewZ * 0.002) + R * step * n2;
    float3 last = pos;
    float  found = 0.0;
    float2 hitUv = 0.0;

    [loop] for (int s = 0; s < SSR_STEPS; ++s)
    {
        last = pos;
        pos  += R * step;
        step *= 1.17;

        float2 uv = uvOfWorld(pos);
        if (any(uv < 0.0) || any(uv > 1.0)) break;

        float sampleZ = gGeometry.SampleLevel(gLinear, uv, 0).a;
        if (sampleZ <= 0.0) continue;

        float rayZ = dot(pos - gCamPosT.xyz, gCamRay0.xyz);
        float diff = rayZ - sampleZ;

        // A depth buffer records a surface, not a solid. The thickness window
        // is the guess about how deep that surface goes; without it every ray
        // that passes behind a thin object reports a hit on it.
        if (diff > 0.0 && diff < gSsr.y + step * 0.6)
        {
            // Halve the last stride until the hit is under the pixel, or every
            // reflected edge is a staircase of strides.
            float3 a = last, b = pos;
            [unroll] for (int r = 0; r < 5; ++r)
            {
                float3 m = (a + b) * 0.5;
                float2 muv = uvOfWorld(m);
                float mz = gGeometry.SampleLevel(gLinear, muv, 0).a;
                float mr = dot(m - gCamPosT.xyz, gCamRay0.xyz);
                if (mz > 0.0 && mr > mz) b = m; else a = m;
            }
            hitUv = uvOfWorld(b);
            found = 1.0;
            break;
        }
    }
    if (found <= 0.0) return src;

    float3 hit = max(gSrc.SampleLevel(gLinear, hitUv, 0).rgb, 0.0);
    // One ray is one sample: a lamp it happens to hit must not be a spark.
    hit = min(hit, luma(scene) * 12.0 + 6.0);

    // Fade at the screen border, or reflections vanish in a hard line exactly
    // where the frame ends and the eye is drawn straight to it.
    float2 edge = abs(hitUv - 0.5) * 2.0;
    float fade = saturate((1.0 - max(edge.x, edge.y)) * 6.0);
    // And fade out the rays that pointed at the camera, where the technique is
    // least reliable.
    fade *= saturate((towards + 0.15) * 3.0);
    // Sharp surfaces get the full effect, the ones near the cutoff taper off.
    // Same cut as the early-out, or a 0.34 barrel would trace and then fade
    // itself to zero against the dielectric threshold.
    fade *= saturate((1.0 - roughness / max(cut, 1e-3)) * 2.0);

    // Schlick. Dielectrics stay at F0 = 0.04; metals take almost everything,
    // which is the whole reason the barrel used to look like painted plastic
    // in the reflection - the prepass had thrown the metallic bit away.
    float NoV = saturate(dot(N, V));
    float F0 = lerp(0.04, 1.00, metallic);
    float F = F0 + (1.0 - F0) * pow(1.0 - NoV, 5.0) * (1.0 - alpha);

    // The shaded pixel already contains the IBL mirror of the sky. Adding the
    // traced hit on top stacks two reflections and blows out paint and wet
    // stone. The weight replaces that environment specular with the thing
    // actually on screen; where the ray faded out, the IBL term is what remains.
    float w = saturate(F * fade * gSsr.w);
    return float4(lerp(scene, hit, w), src.a);
}
