// =============================================================================
//  hair.hlsl - a hair is a strip that faces the camera, two vertices a point,
//  one instance a hair; the points are what hair_cs.hlsl left behind.
//
//  Coverage: never thinner than a pixel, and what is too wide is taken back by
//  covering only some of the samples, a different choice for every hair, pixel
//  and frame. TAA averages them. The prepass writes the depth that way; the
//  scene pass shades only samples of exactly that depth, so both use one vertex
//  shader and what is hidden is never shaded.
//
//  Light: Marschner's three paths in the cheap form Karis published (2016),
//  written again from the formulas; light from hair to hair after Zinke (2008).
// =============================================================================
#include "passes.hlsli"
#include "pbr.hlsli"
#include "hair_shared.hlsli"

cbuffer CBHair : register(b9)
{
    row_major float4x4 gHairClip;     // from "relative to the head bone" to the clip space of this pass
    float4 gHairAt;       // xyz the head bone in the world, w width of a drawn hair, metres
    float4 gHairEye;      // xyz the eye relative to the head bone, w size of a pixel one metre away (a shadow map: of its texel)
    float4 gHairNudge;    // x size of the person, z 1 = a shadow map, w frame number
    float4 gHairColour;   // rgb, w roughness
    float4 gHairLook;     // x shine, y light through, z grey hairs 0..1, w samples of a pixel
    float4 gHairForm;     // x width at the tip against the root, y from where on it thins, z darkest root, w how much colours differ
    uint4  gHairCount;    // x points of a hair, y every n-th hair is drawn, z every n-th point, w its first hair
    uint4  gHairFirst;    // x where its points start
    uint2  gHairLine, gHairStrand;
};

struct HairV
{
    float4 clip  : SV_POSITION;
    float3 pos   : TEXCOORD0;       // relative to the head bone
    float3 dir   : TEXCOORD1;
    float4 look  : TEXCOORD2;       // x covered share, y depth of hair to the sun, z open to the sky, w along the hair
    nointerpolation float3 own : TEXCOORD3;   // x its number, y tint, z grey
};

uint4 pointOf(uint i) { return vk::RawBufferLoad<uint4>(hairAddr(gHairLine) + (uint64_t)i*16, 16); }

HairV VSHair(uint v : SV_VertexID, uint inst : SV_InstanceID)
{
    HairV o;
    const uint n = gHairCount.x, k = gHairCount.z, h = inst*gHairCount.y, j = min((v >> 1)*k, n - 1u), at = gHairFirst.x + h*n;
    const uint4 raw = pointOf(at + j);
    const float3 p = asfloat(raw.xyz);
    const float3 a = asfloat(pointOf(at + max(j, k) - k).xyz), b = asfloat(pointOf(at + min(j + k, n - 1u)).xyz);
    const float3 T = normalize(b - a + float3(0, 1e-7, 0));
    const float3 toEye = gHairNudge.z > 0.5 ? gHairEye.xyz : gHairEye.xyz - p;
    const float3 side = normalize(cross(T, toEye) + float3(1e-7, 0, 0));
    const float t = (float)j/(float)(n - 1);
    const float px = gHairNudge.z > 0.5 ? gHairEye.w : gHairEye.w*max(dot(p - gHairEye.xyz, gCamFwd.xyz), 0.05);
    const float real_ = gHairAt.w*lerp(1.0, gHairForm.x, smoothstep(gHairForm.y, 1.0, t));
    const float wide = max(real_, px*1.05);
    precise float3 q = p + side*(wide*((v & 1u) ? 0.5 : -0.5));
    precise float4 c = mul(float4(q, 1.0), gHairClip);
    if (gHairNudge.z < 0.5) c.xy += gRt.zw*c.w;      // the TAA nudge, as in every camera pass
    o.clip = c;
    o.pos = q;
    o.dir = T;
    o.look = float4(real_/wide, f16tof32(raw.w & 0xffffu), f16tof32(raw.w >> 16), t);
    const uint look = vk::RawBufferLoad<uint>(hairAddr(gHairStrand) + (uint64_t)(gHairCount.w + h)*32 + 24, 4);
    o.own = float3((float)(h & 0xffffu), (float)((look >> 16) & 255u)/255.0, hairHash(h*7u + 5u) < gHairLook.z ? 1.0 : 0.0);
    return o;
}

// Which samples this hair covers.
uint coverOf(HairV i)
{
    const uint n = (uint)gHairLook.w;
    // Every pixel of every hair starts somewhere else and then goes through the
    // samples in turn (golden ratio), so few frames make the average, not many.
    const float r = hairHash(((uint)i.clip.x*1973u + (uint)i.clip.y*9277u + (uint)i.own.x*26699u) | 1u), f = gHairNudge.w;
    const float want = i.look.x*(float)n;
    const uint many = (uint)(want + frac(r + f*0.618034));                   // the right number on average
    if (many >= n) return (1u << n) - 1u;
    const uint first = ((uint)(r*4096.0) + (uint)f) % n;
    uint m = 0;
    for (uint k = 0; k < many; ++k) m |= 1u << ((first + k) % n);
    return m;
}

float4 PSHairPre(HairV i, out uint cover : SV_Coverage) : SV_Target
{
    cover = coverOf(i);
    if (cover == 0u) discard;
    const float3 V = normalize(gHairEye.xyz - i.pos), T = normalize(i.dir);
    return packPrepass(normalize(V - T*dot(V, T)), 0.9, 0.0, gHairAt.xyz + i.pos*gHairNudge.x);
}

void PSHairShadow(HairV i)
{
    const float r = hairHash(((uint)i.clip.x*1973u + (uint)i.clip.y*9277u + (uint)i.own.x*26699u) | 1u);
    if (r > i.look.x*(float)gHairCount.y) discard;
}

float bell(float b, float x) { return exp(-0.5*x*x/(b*b))/(2.5066283*b); }
float skinOfHair(float c) { const float f = 1.0 - c; const float f2 = f*f; return 0.0465 + 0.9535*f2*f2*f; }      // Schlick, index 1.55

// Light from L, seen from V, on a hair along T. `through` 0..1: how much of the light reaches it straight.
float3 hairLight(float3 T, float3 V, float3 L, float3 colour, float rough, float through)
{
    const float sl = clamp(dot(T, L), -1.0, 1.0), sv = clamp(dot(T, V), -1.0, 1.0), vl = dot(V, L);
    const float cd = cos(0.5*abs(asin(sv) - asin(sl)));
    const float3 lp = L - T*sl, vp = V - T*sv;
    const float cp = dot(lp, vp)*rsqrt(dot(lp, lp)*dot(vp, vp) + 1e-4), ch = sqrt(saturate(0.5 + 0.5*cp));
    const float n1 = 1.19/cd + 0.36*cd, shift = 0.035, b = rough*rough;
    float3 s = 0;
    // R: off the surface, towards the root, white
    {
        const float m = bell(max(b, 0.02), sl + sv + 2.0*shift);
        s += m*0.25*ch*skinOfHair(sqrt(saturate(0.5 + 0.5*vl)))*gHairLook.x;
    }
    // TT: through it
    {
        const float a = 1.0/n1, h = ch*(1.0 + a*(0.6 - 0.8*cp)), f = skinOfHair(cd*sqrt(saturate(1.0 - h*h)));
        const float3 tint = pow(colour, 0.5*sqrt(saturate(1.0 - h*a*h*a))/cd);
        // A single hair keeps this lobe narrow; the hairs before it have already spread it.
        s += (0.35*bell(max(0.5*b, 0.02), sl + sv - shift) + 0.65*bell(0.30, sl + sv - shift))*exp(-3.65*cp - 3.98)*(1.0 - f)*(1.0 - f)*tint*gHairLook.y*through;
    }
    // TRT: in, off the back wall, out; coloured, towards the tip
    {
        const float f = skinOfHair(cd*0.5);
        s += bell(max(2.0*b, 0.02), sl + sv - 4.0*shift)*exp(17.0*cp - 16.78)*(1.0 - f)*(1.0 - f)*f*pow(colour, 0.8/cd);
    }
    // What has gone from hair to hair before it comes out: soft, and more coloured the deeper.
    const float3 N = normalize(V - T*sv + 1e-4);
    const float wrap = saturate((dot(N, L) + 1.0)*0.25), y = max(dot(colour, float3(0.2126, 0.7152, 0.0722)), 1e-4);
    s += pow(colour, 0.72)*(wrap/3.14159)*pow(max(colour/y, 1e-3), 1.0 - through)*0.75;
    s += pow(colour, 0.7)*(0.24*gHairLook.y*through*saturate(-vl)*saturate(1.0 - sl*sl));          // against the light it glows
    return max(s, 0.0);
}

float4 shade(HairV i)
{
    // No two hairs lie quite the same way or equally deep: that is what the eye reads as hair.
    const uint me = (uint)i.own.x; const float r0 = hairHash(me*3u + 11u), r1 = hairHash(me*3u + 12u), r2 = hairHash(me*3u + 13u);
    const float3 T = normalize(normalize(i.dir) + (float3(r0, r1, r2) - 0.5)*0.16), V = normalize(gHairEye.xyz - i.pos), world = gHairAt.xyz + i.pos*gHairNudge.x;
    // Colour: pigment differs from hair to hair, roots a little darker, grey hairs have none.
    const float tint = i.own.y*2.0 - 1.0;
    float3 colour = pow(gHairColour.rgb, 1.0 - 0.55*tint*gHairForm.w)*lerp(gHairForm.z, 1.0, smoothstep(0.0, 0.22, i.look.w));
    colour = lerp(colour, float3(0.62, 0.61, 0.59)*(0.85 + 0.3*i.own.y), i.own.z);
    const float rough = clamp(gHairColour.w*(0.9 + 0.2*i.own.y), 0.1, 1.0);
    const float sky = saturate(i.look.z);

    // The sun: hair in the way from the grid, everything else from the shadow maps, asked past the hair.
    const float3 L = gLightDir.xyz;
    const float3 pass_ = exp(-i.look.y*lerp(float3(0.34, 0.42, 0.50), float3(0.16, 0.19, 0.23), saturate(colour*1.6)));
    const float sun = shadowFactor(world + L*0.16, L, 1.0);
    float3 c = hairLight(T, V, L, colour, rough, exp(-0.45*i.look.y))*pass_*gLightColor.rgb*sun;

    // The sky: a hair takes it from all round. Its shine is a stripe across, so the mirror looks along the plane across the hair.
    const float3 N = normalize(V - T*dot(V, T) + 1e-4);
    const float3 round_ = 0.5*(gIrradiance.SampleLevel(gIblSamp, normalize(N + float3(0, 0.6, 0)), 0).rgb + gIrradiance.SampleLevel(gIblSamp, normalize(-T*sign(T.y + 1e-4) + N*0.5), 0).rgb*0.5 + gIrradiance.SampleLevel(gIblSamp, float3(0, 1, 0), 0).rgb*0.5);
    const float3 R = normalize(reflect(-V, N) + float3(0, 0.35, 0) + N*0.3);
    const float3 mirror = gSpecular.SampleLevel(gIblSamp, R, 0.62*max(gIblParams.x - 1.0, 0.0)).rgb;
    const float3 deep = pow(max(colour, 1e-3), 0.78 + 0.5*(1.0 - sky));
    c += (round_*deep*(1.35*(0.12 + 0.88*sky)) + mirror*(0.036*gHairLook.x)*sky)*gIblParams.y;

    // Lamps
    const int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    for (int k = 0; k < n; ++k)
    {
        const float3 to = gLights[k].posRange.xyz - world; const float d2 = dot(to, to), range = gLights[k].posRange.w;
        if (d2 >= range*range) continue;
        const float3 D = to/sqrt(max(d2, 1e-8));
        float a = distanceAttenuation(d2, range, max(gLights[k].cone.y - 1.0, 0.0));
        if (gLights[k].cone.y > 0.5) { const float o = gLights[k].cone.x, q = saturate((dot(-D, gLights[k].dirInner.xyz) - o)/max(gLights[k].dirInner.w - o, 1e-4)); a *= q*q; }
        if (a <= 1e-5) continue;
        if ((int)gLights[k].cone.z >= 0) a *= spotShadowFactor((int)gLights[k].cone.z, world + D*0.13, D);
        if ((int)gLights[k].cone.w >= 0) a *= pointShadowFactor((int)gLights[k].cone.w, world + D*0.13, D, gLights[k].posRange.xyz);
        // No grid towards each lamp: which side of the head it is on, and how deep the hair lies.
        const float3 up = normalize(i.pos - float3(0, 0.07, 0)); const float side = smoothstep(-0.45, 0.35, dot(up, D));
        c += hairLight(T, V, D, colour, rough, sky*side)*(gLights[k].color.rgb*gLights[k].color.w*a*side*lerp(0.25, 1.0, sky));
    }
    c *= lerp(0.42, 1.38, r1*r1*0.4 + r2*0.6);
    c = applyWaterLight(c, world, N, sun);
    return float4(applyFog(c, world), 1.0);
}

[earlydepthstencil]
float4 PSHair(HairV i) : SV_Target { return shade(i); }
