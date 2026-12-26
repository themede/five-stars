// =============================================================================
//  rt_trace.hlsl - the rays. One full screen pass per effect, one ray to a
//  pixel, noise out; rt_denoise.hlsl makes a picture of it.
//
//    PSSun      r what fraction of the sun is seen, g metres to what hides it
//    PSLamps    rgb the lamps' light that arrives over the light they send
//    PSAmbient  rgb light from everything else over the open sky's, for diffuse
//    PSReflect  rgb what the mirror ray meets, a its length (0 = no ray)
//    PSView     the debug view: the world as rays have it
//
//  Rays start from the depth prepass, so the first hit costs nothing.
// =============================================================================
#include "rt_scene.hlsli"
#include "rt_screen.hlsli"

// ------------------------------------------------------------------- noise ---
// Interleaved gradient noise walked by the frame number: neighbours in space
// and in time land far apart, which is what the denoiser and TAA average best.
float  noise1(float2 px, float shift) { return ign(px + 5.588238 * fmod(gRtFrame.x + shift * 13.0, 64.0) + shift * 23.71); }
float2 noise2(float2 px, float shift)
{
    const float a = noise1(px, shift), b = noise1(px.yx * float2(1.0, -1.0) + 61.0, shift + 3.0);
    return float2(a, b);
}

float3x3 frameOf(float3 n)
{
    const float s = n.z >= 0.0 ? 1.0 : -1.0, a = -1.0 / (s + n.z), b = n.x * n.y * a;
    return float3x3(float3(1.0 + s * n.x * n.x * a, s * b, -s * n.x), float3(b, s + n.y * n.y * a, -n.y), n);
}
float3 inCone(float3 axis, float cosMax, float2 u)
{
    const float z = lerp(1.0, cosMax, u.x), r = sqrt(saturate(1.0 - z * z)), a = 6.2831853 * u.y;
    return normalize(mul(float3(r * cos(a), r * sin(a), z), frameOf(axis)));
}
float3 onHemisphere(float3 n, float2 u)
{
    const float r = sqrt(u.x), a = 6.2831853 * u.y;
    return normalize(mul(float3(r * cos(a), r * sin(a), sqrt(saturate(1.0 - u.x))), frameOf(n)));
}

// Off the surface by what the half float depth may be wrong by.
float3 lift(RtPixel p) { return p.P + p.N * (0.004 + p.z * 0.0014) - p.ray * (p.z * 0.0008); }

// --------------------------------------------------------------------- sun ---
float2 PSSun(FullOut i) : SV_Target
{
    RtPixel p = rtPixelAt(i.clip.xy);
    if (p.z <= 0.0 || gLightColor.w <= 0.0) return float2(1.0, 0.0);
    // Turned from the sun already, but a leaf or a blade lets light through and
    // the shading normal is not the triangle's: only what is well behind is skipped.
    // Half a degree of sun, a touch more under a hazy sky.
    const float cosMax = lerp(0.999989, 0.99985, saturate(gSky.w));
    const float3 d = inCone(gLightDir.xyz, cosMax, noise2(i.clip.xy, 0.0));
    const float t = rtBlocker(lift(p), d, 0.002, 600.0, RTM_ALL);
    return float2(t < 0.0 ? 1.0 : 0.0, max(t, 0.0));
}

// ------------------------------------------------------------------- lamps ---
float4 PSLamps(FullOut i) : SV_Target
{
    RtPixel p = rtPixelAt(i.clip.xy);
    if (p.z <= 0.0) return float4(1, 1, 1, 0);
    const int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    // The normal of the prepass is smoother than the one that will be lit, so a
    // lamp just under its horizon still counts a little.
    float3 sum = 0.0, kept = 0.0; float total = 0.0, keptW = 0.0, u = noise1(i.clip.xy, 1.0);
    int which = -1;
    [loop] for (int k = 0; k < n; ++k)
    {
        const float3 toL = gLights[k].posRange.xyz - p.P;
        const float d2 = dot(toL, toL), range = gLights[k].posRange.w;
        if (d2 >= range * range) continue;
        const float3 L = toL / sqrt(max(d2, 1e-8));
        float a = distanceAttenuation(d2, range, max(gLights[k].cone.y - 1.0, 0.0));
        if (gLights[k].cone.y > 0.5)
        {
            const float cd = dot(-L, gLights[k].dirInner.xyz), outer = gLights[k].cone.x;
            const float t = saturate((cd - outer) / max(gLights[k].dirInner.w - outer, 1e-4));
            a *= t * t;
        }
        const float3 e = gLights[k].color.rgb * (gLights[k].color.w * a * (0.04 + saturate(dot(p.N, L))));
        const float w = rtLum(e);
        if (w <= 1e-6) continue;
        sum += e; total += w;
        const float q = w / total;
        if (u < q) { u /= q; kept = e; keptW = w; which = k; }
        else u = (u - q) / max(1.0 - q, 1e-6);
    }
    if (which < 0) return float4(1, 1, 1, 0);
    // Somewhere on the lamp: a bulb is a fist, a screen is as big as it is.
    const float radius = max(gLights[which].cone.y - 1.0, 0.05);
    const float2 v = noise2(i.clip.xy, 2.0);
    float3 at = gLights[which].posRange.xyz;
    if (gLights[which].cone.y > 1.0)
    {
        const float3x3 f = frameOf(gLights[which].dirInner.xyz);
        const float r = radius * sqrt(v.x), ang = 6.2831853 * v.y;
        at += f[0] * (r * cos(ang)) + f[1] * (r * sin(ang));
    }
    else at += inCone(float3(0, 1, 0), -1.0, v) * radius;
    const float3 o = lift(p), to = at - o;
    const float dist = length(to);
    // Stopping short of the lamp: the bulb sits inside its own fitting.
    const float skip = gLights[which].cone.y > 1.0 ? 0.05 : 0.22;
    const bool seen = dist <= skip * 1.5 || rtClear(o, to / dist, 0.002, dist - skip, RTM_LAMPS);
    return float4(seen ? min(kept * (total / keptW) / max(sum, 1e-6), 8.0) : 0.0, 0.0);
}

// ----------------------------------------------------------------- ambient ---
// The light a diffuse surface gets from everything but the sun and the lamps,
// as a ratio to the open sky's: sky where the ray gets away, the lit world
// where it does not. One ray is both the occlusion and the bounce.
float4 PSAmbient(FullOut i) : SV_Target
{
    RtPixel p = rtPixelAt(i.clip.xy);
    if (p.z <= 0.0) return float4(1, 1, 1, 0);
    const float3 d = onHemisphere(p.N, noise2(i.clip.xy, 4.0));
    const float3 o = lift(p);
    const bool bounce = gRtTrace.x > 0.5;
    [branch] if (!bounce)
    {
        // Occlusion alone: how near, not what.
        const float reach = gRtTrace.y;
        const float t = rtBlocker(o, d, 0.002, reach, RTM_ALL);
        const float a = t < 0.0 ? 1.0 : saturate(t / reach);
        return float4((a * a).xxx, 0.0);
    }
    const float3 open = max(gIrradiance.SampleLevel(gIblSamp, p.N, 0).rgb * gIblParams.y, 1e-4);
    RtHit h = rtTrace(o, d, 0.002, 200.0, RTM_ALL);
    float3 c;
    [branch] if (h.hit)
    {
        RtSurf s = rtSurface(h, o, d, 0.08);
        // A sign or a bulb is asked by name in PSLamps; met by chance it would count twice, and sparkle.
        if (s.lamp) s.glow = 0.0;
        c = rtShade(s, d, noise1(i.clip.xy, 7.0), 0.0);
    }
    else c = rtSky(d, 3.0);
    // The cosine is in the choice of ray, and gIrradiance is a mean over it as
    // well: the two compare as they are.
    return float4(min(c, max(open * 12.0, 2.0)) / open, 0.0);
}

// -------------------------------------------------------------- reflection ---
// Heitz 2018, a normal out of those the eye can see.
float3 visibleNormal(float3 v, float a, float2 u)
{
    const float3 h = normalize(float3(a * v.xy, v.z));
    const float l2 = dot(h.xy, h.xy);
    const float3 t1 = l2 > 1e-8 ? float3(-h.y, h.x, 0) / sqrt(l2) : float3(1, 0, 0), t2 = cross(h, t1);
    const float r = sqrt(u.x), ang = 6.2831853 * u.y, x = r * cos(ang), s = 0.5 * (1.0 + h.z);
    const float y = lerp(sqrt(saturate(1.0 - x * x)), r * sin(ang), s);
    const float3 n = x * t1 + y * t2 + sqrt(saturate(1.0 - x * x - y * y)) * h;
    return normalize(float3(a * n.xy, max(n.z, 1e-6)));
}

float4 PSReflect(FullOut i) : SV_Target
{
    RtPixel p = rtPixelAt(i.clip.xy);
    if (p.z <= 0.0 || p.rough > gRtTrace.z) return 0.0;
    const float3 V = -p.ray;
    float3 d = reflect(p.ray, p.N);
    [branch] if (p.rough > 0.06)
    {
        // The widest tenth of the lobe is left out: it is all noise and no picture.
        const float3x3 f = frameOf(p.N);
        float2 u = noise2(i.clip.xy, 9.0);
        u.x *= 0.88;
        const float3 m = mul(visibleNormal(mul(f, V), p.rough * p.rough, u), f);
        d = reflect(p.ray, m);
    }
    if (dot(d, p.N) < 0.01) d = normalize(d + p.N * (0.02 - dot(d, p.N)));
    const float3 o = lift(p);
    const float reach = 260.0;
    RtHit h = rtTrace(o, d, 0.004, reach, RTM_ALL);
    float3 c;
    [branch] if (h.hit)
    {
        RtSurf s = rtSurface(h, o, d, 0.0012 + p.rough * p.rough);
        c = rtShade(s, d, noise1(i.clip.xy, 11.0), 1.0);
        const float haze = 1.0 - exp(-gFog.z * h.t);
        c = lerp(c, airLight(d), haze);
    }
    else c = rtSky(d, p.rough * max(gIblParams.x - 1.0, 0.0));
    return float4(min(c, 60.0), h.t);
}

// ------------------------------------------------------------------- debug ---
// Primary rays, so what is missing here is missing for every effect. 1 shaded,
// 2 colour, 3 normals, 4 one colour to an instance, 5 against the prepass:
// green where the two agree, red where the ray is short, blue where it is long.
float4 PSView(FullOut i) : SV_Target
{
    const float3 d = normalize(rtRay(i.clip.xy));
    RtHit h = rtTrace(gCamPos.xyz, d, 0.05, 1000.0, RTM_ALL);
    const int mode = (int)gRtTrace.w;
    if (mode == 5)
    {
        RtPixel p = rtPixelAt(i.clip.xy);
        const float mine = h.hit ? h.t * dot(d, gCamFwd.xyz) : 0.0;
        if (p.z <= 0.0) return float4(h.hit ? float3(1, 0, 1) : 0.0, 1);
        const float off = (h.hit ? mine : 1000.0) - p.z, tol = 0.01 + p.z * 0.003;
        return float4(abs(off) < tol ? float3(0, 0.25, 0) : off < 0.0 ? float3(1, 0, 0) : float3(0, 0, 1), 1);
    }
    // From the prepass, as the effects start: 6 its roughness, 7 what a perfect
    // mirror there would show, 8 how far what hides the sun is (blue near, red 200 m).
    if (mode >= 6)
    {
        RtPixel p = rtPixelAt(i.clip.xy);
        if (p.z <= 0.0) return 0.0;
        if (mode == 6) return float4(p.rough.xxx, 1);
        if (mode == 8)
        {
            const float t = rtBlocker(lift(p), gLightDir.xyz, 0.002, 600.0, RTM_ALL);
            return t < 0.0 ? float4(0, 1, 0, 1) : float4(saturate(t / 200.0), 0, 1.0 - saturate(t / 200.0), 1);
        }
        const float3 m = reflect(p.ray, p.N), o = lift(p);
        h = rtTrace(o, m, 0.004, 260.0, RTM_ALL);
        return float4(h.hit ? rtShade(rtSurface(h, o, m, 0.0012), m, 0.5, 1.0) : rtSky(m, 0.0), 1);
    }
    if (!h.hit) return float4(rtSky(d, 0.0), 1);
    RtSurf s = rtSurface(h, gCamPos.xyz, d, 0.001);
    if (mode == 2) return float4(s.base, 1);
    if (mode == 3) return float4(s.N * 0.5 + 0.5, 1);
    if (mode == 4) return float4(frac(float3(h.instance, h.instance + 7, h.instance + 19) * 0.61803399), 1);
    return float4(rtShade(s, d, noise1(i.clip.xy, 5.0), 1.0), 1);
}
