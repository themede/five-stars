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
    float4 gTaa;          // xy this frame's jitter in uv, z history feedback
    // The car the camera rides with: a box in the world that moves by itself.
    row_major float4x4 gRideNow;    // rows: its axes, w half its size; then its middle, w 1 when there is one
    row_major float4x4 gRideWas;    // the same a frame ago
};

// Last frame's resolved image, in the same linear radiance the scene is in.
Texture2D gHistory : register(t6);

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
    for (uint s = 0; s < samples; ++s)
    {
        float3 v = max(gSrcMS.Load(px, s).rgb, 0.0);
        float  k = 1.0 / (1.0 + luma(v));
        sum  += v * k;
        wsum += k;
    }
    return float4(sum / max(wsum, 1e-5), 1.0);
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

    float l = max(luma(c * 0.25), 1e-5);
    return clamp(log2(l), gMinLogLum, gMaxLogLum);
}

// Adaptation runs in log space - that is what makes the eye take the same time
// to cross one stop whether the scene is dim or bright. One 1x1 pixel, ping
// ponged against the previous frame.
float4 PSAdapt(VSOut i) : SV_Target
{
    float target = clamp(gLum.SampleLevel(gLinear, float2(0.5, 0.5), gLumTopMip).r,
                         gMinLogLum, gMaxLogLum);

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

float4 PSComposite(VSOut i) : SV_Target
{
    float3 scene = max(gSrc.SampleLevel(gLinear, i.uv, 0).rgb, 0.0) * sceneExposure();
    float3 bloom = max(gBloom.SampleLevel(gLinear, i.uv, 0).rgb, 0.0);

    // A lens adds the scattered highlight; it does not crossfade the picture
    // toward the blur. A mix spends the strength darkening midtones. Both
    // sides are already exposed, and the meter absorbs the extra halo.
    float3 c = scene + bloom * saturate(gBloomStrength);

    c = grade(c);

    int op = (int)gTonemapper;
    if      (op == 0) c = tonemapACES(c);
    else if (op == 1) c = tonemapHable(c);
    else if (op == 2) c = tonemapReinhard(c);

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


// Is this point of the world part of the car, and where was it a frame ago. Everything
// else is taken to stand still.
bool onRide(float3 world, out float3 at)
{
    float3 d = world - gRideNow[3].xyz;
    at = float3(dot(d, gRideNow[0].xyz), dot(d, gRideNow[1].xyz), dot(d, gRideNow[2].xyz));
    return gRideNow[3].w > 0.5 && all(abs(at) < float3(gRideNow[0].w, gRideNow[1].w, gRideNow[2].w));
}
float3 whereBefore(float3 world)
{
    float3 at;
    if (!onRide(world, at)) return world;
    return gRideWas[3].xyz + gRideWas[0].xyz * at.x + gRideWas[1].xyz * at.y + gRideWas[2].xyz * at.z;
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

float4 PSTaa(VSOut i) : SV_Target
{
    float3 here = gSrc.SampleLevel(gLinear, i.uv, 0).rgb;
    float feedback = gTaa.z;
    if (feedback <= 0.0) return float4(here, 1.0);

    // Where this pixel was last frame. The sky has no depth written, so it is
    // reprojected at a long distance rather than skipped: it does not move in
    // the world but it certainly moves on the screen, and a camera turning is
    // exactly when there is most for this pass to fix.
    float4 g = gGeometry.SampleLevel(gLinear, i.uv, 0);
    float  depth = (g.w > 0.0) ? g.w : 5000.0;
    float3 world = gCamPosT.xyz + rayThroughPixel(i.uv) * depth;
    float4 prev = mul(float4(whereBefore(world), 1.0), gPrevViewProj);
    if (prev.w <= 1e-5) return float4(here, 1.0);

    float2 pndc = prev.xy / prev.w;
    float2 puv = float2(pndc.x * 0.5 + 0.5, 0.5 - pndc.y * 0.5);
    // Off the edge of last frame means there IS no history here, which is not
    // the same as a history of black.
    if (any(puv < 0.0) || any(puv > 1.0)) return float4(here, 1.0);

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
            float3 n = rgbToYCoCg(gSrc.SampleLevel(gLinear, i.uv + float2(x, y) * gTexel, 0).rgb);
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
    // so describes the same neighbourhood much more tightly.
    float3 mu = m1 / 9.0;
    float3 sigma = sqrt(max(m2 / 9.0 - mu * mu, 0.0));
    float3 lo = max(mu - 1.25 * sigma, mn);
    float3 hi = min(mu + 1.25 * sigma, mx);

    float3 hist = yCoCgToRgb(clipToBox(lo, hi, rgbToYCoCg(sampleHistory(puv, gTexel))));
    hist = max(hist, 0.0);

    // The further the reprojection had to travel, the more likely what it found
    // belongs to something else. Measured in pixels, so it does not change
    // meaning with the resolution. Gentle, because the clip above is the real
    // defence - lean on this one and the image stops accumulating the moment
    // the camera moves, which is most of the time.
    float travel = length((i.uv - puv) / gTexel);
    feedback *= saturate(1.0 - travel * 0.006);

    // Weighted in inverse luma (Karis). Without it a single very bright sample
    // dominates the average and flickers: the arithmetic mean of HDR values is
    // not what the eye averages, and one firefly survives eight frames of it.
    float wc = (1.0 - feedback) / (1.0 + luma(here));
    float wh = feedback / (1.0 + luma(hist));
    return float4((here * wc + hist * wh) / max(wc + wh, 1e-5), 1.0);
}

// --------------------------------------------------------- motion blur ------
// Reprojection blur: where this pixel was last frame decides the direction and
// the length of the streak. It only knows about the CAMERA moving, because
// nothing here stores per object velocity - which is honest for a camera that
// swings around a character, and wrong for a car crossing the frame. The one car
// that matters most, the player's, is told apart by its box (gRideNow): it stays
// sharp while the street runs past, and the street does not pick up its paint.
#define MB_TAPS 9

float4 PSMotionBlur(VSOut i) : SV_Target
{
    float4 g = gGeometry.SampleLevel(gLinear, i.uv, 0);
    float3 here = gSrc.SampleLevel(gLinear, i.uv, 0).rgb;
    if (g.w <= 0.0) return float4(here, 1.0);     // sky: nothing to reproject

    float3 world = gCamPosT.xyz + rayThroughPixel(i.uv) * g.w;
    float3 at;
    const bool ride = gRideNow[3].w > 0.5, mine = onRide(world, at);
    float4 prev = mul(float4(whereBefore(world), 1.0), gPrevViewProj);
    if (prev.w <= 1e-5) return float4(here, 1.0);

    float2 pndc = prev.xy / prev.w;
    float2 puv = float2(pndc.x * 0.5 + 0.5, 0.5 - pndc.y * 0.5);

    float2 velocity = (i.uv - puv) * gCamPosT.w;
    // A cap, or a fast flick smears the whole frame into mush and the cost of
    // the taps stops buying anything.
    float len = length(velocity);
    if (len < 1e-4) return float4(here, 1.0);
    velocity *= min(len, 0.04) / len;

    float3 sum = here;
    [branch] if (ride && !mine)
    {
        float n = 1.0;
        [unroll] for (int k = 1; k < MB_TAPS; ++k)
        {
            float2 uv = i.uv + velocity * ((float)k / (float)(MB_TAPS - 1) - 0.5);
            float  z = gGeometry.SampleLevel(gLinear, uv, 0).w;
            if (z > 0.0 && onRide(gCamPosT.xyz + rayThroughPixel(uv) * z, at)) continue;
            sum += gSrc.SampleLevel(gLinear, uv, 0).rgb;
            n += 1.0;
        }
        return float4(sum / n, 1.0);
    }
    [unroll] for (int s = 1; s < MB_TAPS; ++s)
    {
        float t = (float)s / (float)(MB_TAPS - 1) - 0.5;
        sum += gSrc.SampleLevel(gLinear, i.uv + velocity * t, 0).rgb;
    }
    return float4(sum / (float)MB_TAPS, 1.0);
}

// ------------------------------------------------------ depth of field ------
// Circle of confusion from the distance to the focal plane, gathered over a
// spiral that fills the disc evenly. Each tap is weighted by ITS OWN blur
// radius, not the centre's: that is what stops a sharp foreground from being
// smeared by the blurred background behind it.
//
// The colour is antialiased and the depth is not: a pixel half covered by a
// cheek has the depth of the street. Blurred by that depth, the outline of a
// person turns to steps. So next to something sharp the blur fades out and the
// antialiased pixel stays.
#define DOF_TAPS 44

float cocFor(float viewZ)
{
    if (viewZ <= 0.0) return gCamRayY.w;            // sky sits at infinity
    float focus = gCamRay0.w;
    float range = max(gCamRayX.w, 0.01);
    return saturate(abs(viewZ - focus) / range) * gCamRayY.w;
}

float4 PSDepthOfField(VSOut i) : SV_Target
{
    float3 here = gSrc.SampleLevel(gLinear, i.uv, 0).rgb;
    float centreZ = gGeometry.SampleLevel(gLinear, i.uv, 0).w;
    float centreCoc = cocFor(centreZ);
    if (centreCoc < 0.35 * gTexel.x) return float4(here, 1.0);

    // how much of the neighbourhood is as blurred as this pixel
    float same = 0.0;
    [unroll] for (int y = -1; y <= 1; ++y)
        [unroll] for (int x = -1; x <= 1; ++x)
            same += saturate(cocFor(gGeometry.SampleLevel(gLinear, i.uv + float2(x, y) * 1.25 * gTexel, 0).w) / centreCoc);
    float blurred = smoothstep(0.62, 0.98, same / 9.0);
    if (blurred <= 0.0) return float4(here, 1.0);

    float3 sum = here * 0.5;
    float  wsum = 0.5;
    float  aspect = gGrade.w;
    float  turn = 6.2831853 * frac(52.9829189 * frac(dot(floor(i.uv / gTexel), float2(0.06711056, 0.00583715))));

    [loop] for (int t = 0; t < DOF_TAPS; ++t)
    {
        float  r = sqrt((t + 0.5) / DOF_TAPS), an = t * 2.39996323 + turn;
        float2 suv = i.uv + r * float2(cos(an), sin(an)) * float2(1.0, aspect) * centreCoc;
        float  coc = cocFor(gGeometry.SampleLevel(gLinear, suv, 0).w);
        float3 c = gSrc.SampleLevel(gLinear, suv, 0).rgb;

        // A tap contributes if its own circle reaches back to us. One very
        // bright tap must not print the pattern of the taps into the picture.
        float w = saturate((coc - 0.25 * centreCoc) / (0.75 * centreCoc));
        w /= 1.0 + 0.6 * dot(c, float3(0.2126, 0.7152, 0.0722));
        sum  += c * w;
        wsum += w;
    }
    return float4(lerp(here, sum / wsum, blurred), 1.0);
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
// =============================================================================
#define SSR_STEPS 28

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
    float3 scene = gSrc.SampleLevel(gLinear, i.uv, 0).rgb;

    float4 g = gGeometry.SampleLevel(gLinear, i.uv, 0);
    float viewZ = g.a;
    if (viewZ <= 0.0) return float4(scene, 1.0);            // sky reflects nothing

    // Rough surfaces would need a prefiltered, many tap gather to look like
    // anything but noise, and the IBL already gives them a believable blurred
    // sky. SSR earns its cost only on the smooth end.
    float roughness, metallic;
    unpackRoughMetal(g.b, roughness, metallic);
    // Metals stay worth a ray a bit past the dielectric cut: a 0.34 barrel
    // (gunmetal) used to be rejected as "too rough" before Fresnel ever ran,
    // which is why packing metallic alone would not have shown on the gun.
    float cut = lerp(gSsr.x, max(gSsr.x, 0.45), metallic);
    if (roughness > cut) return float4(scene, 1.0);

    float3 N = octDecodeP(g.rg);
    float3 P = gCamPosT.xyz + rayThroughPixel(i.uv) * viewZ;
    float3 V = normalize(gCamPosT.xyz - P);
    float3 R = reflect(-V, N);

    // A ray heading back towards the camera can only hit things already in
    // front of the surface, so it is pure cost.
    float towards = dot(R, gCamRay0.xyz);
    if (towards < -0.15) return float4(scene, 1.0);

    // Start off the surface, then grow the step geometrically: fine where the
    // contact reflection lives and coarse out at the far end, which is where a
    // fixed stride spends all its samples for nothing.
    float  step = gSsr.z;
    float3 pos  = P + N * 0.025;
    float3 hit  = 0.0;
    float  found = 0.0;
    float2 hitUv = 0.0;

    [loop] for (int s = 0; s < SSR_STEPS; ++s)
    {
        pos  += R * step;
        step *= 1.22;

        float2 uv = uvOfWorld(pos);
        if (any(uv < 0.0) || any(uv > 1.0)) break;

        float sampleZ = gGeometry.SampleLevel(gLinear, uv, 0).a;
        if (sampleZ <= 0.0) continue;

        float rayZ = dot(pos - gCamPosT.xyz, gCamRay0.xyz);
        float diff = rayZ - sampleZ;

        // A depth buffer records a surface, not a solid. The thickness window
        // is the guess about how deep that surface goes; without it every ray
        // that passes behind a thin object reports a hit on it.
        if (diff > 0.0 && diff < gSsr.y + step)
        {
            // Somewhere in this last stride: halve it until the place is known, or a sign
            // comes back cut into dashes as wide as the stride. A ray that merely went
            // behind something never closes in on it, and marches on.
            float3 a = pos - R * (step / 1.22), b = pos;
            float2 at = uv;
            [loop] for (int k = 0; k < 6; ++k)
            {
                const float3 m = (a + b) * 0.5;
                const float2 mUv = uvOfWorld(m);
                const float mz = gGeometry.SampleLevel(gLinear, mUv, 0).a;
                const float d = dot(m - gCamPosT.xyz, gCamRay0.xyz) - mz;
                if (mz > 0.0 && d > 0.0) { b = m; at = mUv; diff = d; } else a = m;
            }
            if (diff > gSsr.y) continue;
            hitUv = at;
            pos = b;
            found = 1.0;
            break;
        }
    }
    if (found <= 0.0) return float4(scene, 1.0);
    hit = gSrc.SampleLevel(gLinear, hitUv, 0).rgb;
    if (N.y > 0.95 && metallic < 0.5)
    {
        // Wet ground is never a mirror: ripples draw a light out towards the eye, the
        // longer the farther away it is from the ground it is seen in. Even steps of two
        // pixels at most and no noise: nothing after this pass would average it away.
        const float along = length(pos - P), path = along + length(P - gCamPosT.xyz);
        const float spread = min(along * (0.012 + 0.3 * roughness) / path, 0.02);
        float3 sum = 0.0; float all = 0.0;
        [unroll] for (int t = -9; t <= 9; ++t)
        {
            const float o = t / 9.0, w = 1.0 - 0.8 * abs(o);
            sum += gSrc.SampleLevel(gLinear, hitUv + float2(0.0, o * spread), 0).rgb * w;
            all += w;
        }
        hit = sum / all;
    }

    // Fade at the screen border, or reflections vanish in a hard line exactly
    // where the frame ends and the eye is drawn straight to it.
    float2 edge = abs(hitUv - 0.5) * 2.0;
    float fade = saturate((1.0 - max(edge.x, edge.y)) * 6.0);
    // And fade out the rays that pointed at the camera, where the technique is
    // least reliable.
    fade *= saturate((towards + 0.15) * 3.0);
    // Sharp surfaces get the full effect, the ones near the cutoff taper off.
    // Same cut as the early-out, or a 0.34 barrel would trace and then fade
    // itself to zero against the dielectric 0.32 threshold.
    fade *= saturate(1.0 - roughness / max(cut, 1e-3));

    // Schlick. Dielectrics stay at F0 = 0.04; metals take almost everything,
    // which is the whole reason the barrel used to look like painted plastic
    // in the reflection - the prepass had thrown the metallic bit away.
    float NoV = saturate(dot(N, V));
    float F0 = lerp(0.04, 1.00, metallic);
    float F = F0 + (1.0 - F0) * pow(1.0 - NoV, 5.0);

    // The shaded pixel already contains the IBL mirror of the sky. Adding the
    // traced hit on top stacks two reflections and blows out paint and wet
    // stone. The weight replaces that environment specular with the thing
    // actually on screen; where the ray faded out, the IBL term is what remains.
    float w = saturate(F * fade * gSsr.w);
    return float4(lerp(scene, hit, w), 1.0);
}
