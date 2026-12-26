// =============================================================================
//  pbr.hlsli - the material model.
//
//  Cook-Torrance specular (GGX + height correlated Smith + Schlick) and Burley
//  diffuse, parameterised the way every modern engine does it: base colour,
//  roughness, metallic. Conventions worth knowing before touching anything here:
//
//   * roughness is PERCEPTUAL. The GGX alpha is roughness squared. Authoring
//     against alpha directly makes every value below 0.5 feel identical.
//   * metals have no diffuse and take their F0 from the base colour;
//     dielectrics keep their colour in diffuse and reflect a flat 4%.
//   * diffuse carries 1/PI. That makes surfaces about three times darker than
//     the old ad-hoc Lambert, which is correct and is exactly what the auto
//     exposure from stage 1 is there to absorb.
//   * the ambient term is no longer a hemisphere guess - it is the real sky,
//     captured and convolved in IBL.cpp.
// =============================================================================
#ifndef PM_PBR_HLSLI
#define PM_PBR_HLSLI

#include "common.hlsli"

#define PM_PI 3.14159265359
// Must match DetailMaps::sssMaxCurvature().
#define PM_SSS_MAX_CURVATURE 150.0

// Image based lighting, all generated from the engine's own analytic sky.
TextureCube gIrradiance : register(t1);   // cosine convolved, already / PI
TextureCube gSpecular   : register(t2);   // GGX prefiltered, roughness per mip
Texture2D   gBrdfLut    : register(t3);   // split sum DFG term
SamplerState gIblSamp   : register(s1);

// Pre-integrated subsurface scattering, indexed by (N.L, curvature). See
// Textures.cpp for what is in it and why.
Texture2D gSssLut : register(t8);

cbuffer CBIbl : register(b5)
{
    float4 gIblGen;      // generation only: x face, y roughness, z source mip
    float4 gIblParams;   // x = specular mip count, y = intensity
};

// ------------------------------------------------------------------- terms --
// GGX normal distribution. The float3 dance avoids the catastrophic
// cancellation that shows up as banded highlights on smooth surfaces in fp16.
float D_GGX(float NoH, float alpha)
{
    float a = NoH * alpha;
    float k = alpha / max(1.0 - NoH * NoH + a * a, 1e-7);
    return k * k * (1.0 / PM_PI);
}

// Height correlated Smith visibility - includes the 1/(4 NoL NoV) of the
// microfacet denominator, so it is not written out separately below.
float V_SmithGGXCorrelated(float NoV, float NoL, float alpha)
{
    float a2 = alpha * alpha;
    float lv = NoL * sqrt(NoV * NoV * (1.0 - a2) + a2);
    float ll = NoV * sqrt(NoL * NoL * (1.0 - a2) + a2);
    return 0.5 / max(lv + ll, 1e-6);
}

float3 F_Schlick(float u, float3 f0)
{
    float f = pow(1.0 - u, 5.0);
    return f0 + (1.0 - f0) * f;
}

float F_Schlick1(float u, float f0, float f90)
{
    return f0 + (f90 - f0) * pow(1.0 - u, 5.0);
}

// Burley diffuse: rough surfaces keep a little more light at grazing angles
// than Lambert does. Subtle on its own, but it is what stops rough cloth from
// reading as flat paper next to a smooth surface.
float Fd_Burley(float NoV, float NoL, float LoH, float roughness)
{
    float f90 = 0.5 + 2.0 * roughness * LoH * LoH;
    return F_Schlick1(NoL, 1.0, f90) * F_Schlick1(NoV, 1.0, f90) * (1.0 / PM_PI);
}

// ---------------------------------------------------------------- surface ---
struct Surface {
    float3 N;
    float3 V;
    float3 baseColor;
    float  roughness;     // perceptual
    float  metallic;
    float  ao;
    float  reflectance;   // dielectric F0 knob, 0.5 = the usual 4%
    float  sss;           // 0 opaque, 1 skin
    float  curvature;     // 1/metres, measured from the shading normal
    float3 Ns;            // skin: the normal of the flesh, without pores; light under the skin follows it
    float  soft;          // 1 a face: its photographs already hold some shade, so light wraps further
};

Surface makeSurface(float3 N, float3 worldPos, float3 baseColor,
                    float roughness, float metallic, float ao)
{
    Surface s;
    s.N = normalize(N);
    s.V = normalize(gCamPos.xyz - worldPos);
    s.baseColor = baseColor;
    s.roughness = clamp(roughness, 0.045, 1.0);   // below this GGX aliases badly
    s.metallic  = saturate(metallic);
    s.ao        = saturate(ao);
    s.reflectance = 0.5;
    s.sss = 0.0;
    s.soft = 0.0;
    s.Ns = s.N;

    // Curvature straight off the derivatives: how fast the normal turns per
    // metre of surface. It costs two fwidth calls and is what lets one lookup
    // table serve a nose, a cheek and a forehead, which curve very differently.
    s.curvature = length(fwidth(s.N)) / max(length(fwidth(worldPos)), 1e-5);
    return s;
}

float3 diffuseColorOf(Surface s) { return s.baseColor * (1.0 - s.metallic); }

float3 f0Of(Surface s)
{
    float dielectric = 0.16 * s.reflectance * s.reflectance;
    return lerp(dielectric.xxx, s.baseColor, s.metallic);
}

// ------------------------------------------------------------ direct light --
float3 directLight(Surface s, float3 L, float3 lightColor, float shadow)
{
    float3 H = normalize(s.V + L);
    float rawNoL = dot(s.N, L);
    float NoL = saturate(rawNoL);
    // Skin still returns light a little past the terminator, so the usual early
    // out on N.L would cut off the exact band the effect exists to produce.
    if (shadow <= 0.0) return 0.0;
    if (NoL <= 0.0 && s.sss <= 0.0) return 0.0;

    float NoV = abs(dot(s.N, s.V)) + 1e-5;
    float NoH = saturate(dot(s.N, H));
    float LoH = saturate(dot(L, H));

    float alpha = s.roughness * s.roughness;
    float3 f0 = f0Of(s);
    float3 Fr = D_GGX(NoH, alpha) * V_SmithGGXCorrelated(NoV, NoL, alpha) * F_Schlick(LoH, f0);
    if (s.sss > 0.0) {
        // Skin shines twice: a wide lobe off the rough surface, a narrow one off the oil. They share one budget.
        float a2 = max(alpha * .42, .02);
        Fr = lerp(Fr, D_GGX(NoH, a2) * V_SmithGGXCorrelated(NoV, NoL, a2) * F_Schlick(LoH, f0), .18 * s.sss);
    }
    // One bounce between microfacets is all GGX integrates. The rest of the
    // energy never comes back, and a rough metal goes dark because of it.
    // The LUT already knows how much a perfect mirror returns at this view
    // and roughness; what is missing is put back on the lobe. A dielectric
    // barely moves - its F0 is four percent - which is why cloth stays put
    // and a gunmetal barrel does not.
    float2 dfg = gBrdfLut.SampleLevel(gIblSamp, float2(NoV, s.roughness), 0).rg;
    float Ess = saturate(dfg.x + dfg.y);
    Fr *= 1.0 + f0 * (1.0 / max(Ess, 0.20) - 1.0);
    float3 Fd = diffuseColorOf(s) * Fd_Burley(NoV, NoL, LoH, s.roughness);

    // The scattering table REPLACES N.L on the diffuse term - it already is the
    // cosine falloff, only integrated through skin. Specular is untouched: an
    // oily highlight sits on the surface and never goes under it.
    float3 diffuseFall = NoL.xxx;
    if (s.sss > 0.0)
    {
        // Red travels furthest and sees the least of a pore, blue sees all of it.
        float flesh = dot(s.Ns, L), row = sqrt(saturate(s.curvature / PM_SSS_MAX_CURVATURE));
        float3 at = lerp(rawNoL.xxx, flesh.xxx, float3(.85,.55,.30)) * .5 + .5;
        float3 wrapped = float3(gSssLut.SampleLevel(gIblSamp, float2(at.r,row), 0).r,
                                gSssLut.SampleLevel(gIblSamp, float2(at.g,row), 0).g,
                                gSssLut.SampleLevel(gIblSamp, float2(at.b,row), 0).b);
        diffuseFall = lerp(diffuseFall, wrapped, s.sss);
        float w = saturate((flesh + .42) / 1.42);
        diffuseFall = lerp(diffuseFall, w * lerp(float3(1.0,.88,.81), float3(.94,.94,.94), w), s.soft * .55);
    }

    return (Fd * diffuseFall + Fr * NoL) * lightColor * shadow;
}

// ---------------------------------------------------------------- lights ----
#define PM_MAX_LIGHTS 32

struct PunctualGPU
{
    float4 posRange;   // xyz position, w range
    float4 color;      // rgb colour, w intensity
    float4 dirInner;   // xyz spot direction, w cos(inner)
    float4 cone;       // x cos(outer), y 0 point, else 1 + source radius in metres
};

#define PM_MAX_SPOT_SHADOWS 8
#define PM_MAX_POINT_SHADOWS 4
#define PM_POINT_SHADOW_SIZE 512.0

// Shadow atlas for the spot lights, one tile per shadowed lamp. t6 belongs to
// the prepass geometry the particle pass reads for soft intersection.
Texture2D gSpotShadow : register(t7);
// One cube per shadowed point light. A cube rather than six atlas tiles for
// one reason above all: the filter taps of a pixel near a face edge cross onto
// the neighbouring face, and only the hardware cube path knows how to follow
// them there. In an atlas they walk into whatever lamp was packed next door.
TextureCubeArray gPointShadow : register(t9);

cbuffer CBLights : register(b8)
{
    float4 gLightCount;
    PunctualGPU gLights[PM_MAX_LIGHTS];
    row_major float4x4 gSpotViewProj[PM_MAX_SPOT_SHADOWS];
    float4 gSpotAtlas[PM_MAX_SPOT_SHADOWS];   // xy uv offset, zw uv scale
    float4 gPointNearFar[PM_MAX_POINT_SHADOWS];   // x near, y far
};

// Inverse square, windowed to zero at the light's range. The falloff of a real
// point light never reaches zero, so some cutoff is unavoidable; without the
// window the light would visibly pop off as a surface crosses the boundary.
// A source with a size stops getting brighter once it fills the view: a screen
// ten metres wide is not a spark, and treating it as one burns a hole in
// whatever stands next to it.
float distanceAttenuation(float d2, float range, float radius)
{
    float inv = 1.0 / max(d2 + radius * radius, 1e-4);
    float t = saturate(d2 / (range * range));
    float window = saturate(1.0 - t * t);
    return inv * window * window;
}

// One tile of the atlas, sampled with the same comparison sampler the cascades
// use. Normal offset again rather than a depth bias, for the same reason: a bias
// big enough to kill the acne would lift the shadow off the feet.
float spotShadowFactor(int slot, float3 worldPos, float3 N)
{
    float4 lp = mul(float4(worldPos + N * 0.035, 1.0), gSpotViewProj[slot]);
    if (lp.w <= 0.0) return 1.0;
    float3 sp = lp.xyz / lp.w;
    if (sp.z <= 0.0 || sp.z >= 1.0) return 1.0;

    float2 uv = float2(sp.x * 0.5 + 0.5, -sp.y * 0.5 + 0.5);
    if (any(uv < 0.0) || any(uv > 1.0)) return 1.0;
    uv = gSpotAtlas[slot].xy + uv * gSpotAtlas[slot].zw;

    // The taps are scaled by the tile, not the atlas, or the filter would be
    // four times wider than intended and reach into the neighbouring lamp.
    float2 step = gSpotAtlas[slot].zw * (1.4 / SHADOW_SIZE);
    float s = 0.0;
    [unroll] for (int i = 0; i < 8; ++i)
        s += gSpotShadow.SampleCmpLevelZero(gShadowSamp, uv + kPoisson[i * 2] * step,
                                            sp.z - 0.0012);
    return s * 0.125;
}


// A point light's shadow. The direction from the lamp to the pixel is the whole
// lookup - no matrix, because all six faces share one projection and differ
// only in which axis they call forward.
float pointShadowFactor(int slot, float3 worldPos, float3 N, float3 lightPos)
{
    float3 d = worldPos + N * 0.035 - lightPos;
    float zn = gPointNearFar[slot].x;
    float zf = gPointNearFar[slot].y;

    // The dominant axis IS the view depth of whichever face this direction
    // lands on, which is what lets one line of arithmetic stand in for six
    // projection matrices.
    float3 a = abs(d);
    float zview = max(a.x, max(a.y, a.z));
    if (zview <= zn || zview >= zf) return 1.0;

    // Bias in METRES and then project, rather than biasing the projected value.
    // A constant offset in post-projection depth means half a millimetre at the
    // far plane and several metres at the near one, which is how a lamp ends up
    // with clean shadows across the room and acne directly under it.
    float slope = 1.0 - saturate(dot(N, normalize(-d)));
    float zb = zview + 0.02 + zview * (0.006 + 0.05 * slope);
    float ref = zf * (1.0 - zn / zb) / (zf - zn);

    float3 nd = d / max(length(d), 1e-5);
    float3 up = (abs(nd.y) > 0.95) ? float3(1, 0, 0) : float3(0, 1, 0);
    float3 u = normalize(cross(up, nd));
    float3 v = cross(nd, u);
    // Two texels of a face, expressed as an angle off the centre direction.
    float r = 2.0 / PM_POINT_SHADOW_SIZE;

    float sum = 0.0;
    [unroll] for (int i = 0; i < 8; ++i)
    {
        float3 o = nd + (u * kPoisson[i * 2].x + v * kPoisson[i * 2].y) * r;
        sum += gPointShadow.SampleCmpLevelZero(gShadowSamp, float4(o, (float)slot), ref);
    }
    return sum * 0.125;
}

// Something close by that hangs over this pixel and is too small for a shadow map: xyz up from it, w how much it hides.
static float4 gHood = 0;

float3 evalPunctualLights(Surface s, float3 worldPos)
{
    float3 sum = 0.0, seen = 1.0;
    [branch] if (rtOn(RT_LAMPS))
    {
        // One answer for all the lamps together: how much of what they send gets here.
        int3 px;
        if (rtPixelOf(worldPos, px)) seen = rtLight(px.xy, 1).rgb;
    }
    int n = min((int)gLightCount.x, PM_MAX_LIGHTS);

    for (int i = 0; i < n; ++i)
    {
        float3 toL = gLights[i].posRange.xyz - worldPos;
        float  d2  = dot(toL, toL);
        float  range = gLights[i].posRange.w;
        if (d2 >= range * range) continue;

        float d = sqrt(max(d2, 1e-8));
        float3 L = toL / d;

        float atten = distanceAttenuation(d2, range, max(gLights[i].cone.y - 1.0, 0.0));

        if (gLights[i].cone.y > 0.5)
        {
            // Smooth cone edge between the inner and outer angles. Squared so
            // the penumbra of a spot falls off like light, not like a ramp.
            float cd = dot(-L, gLights[i].dirInner.xyz);
            float outer = gLights[i].cone.x;
            float t = saturate((cd - outer) / max(gLights[i].dirInner.w - outer, 1e-4));
            atten *= t * t;
        }
        if (atten <= 1e-5) continue;

        // Lights that were given a map this frame cast; the rest, which are the
        // far and the faint ones, still light the scene but shine through walls.
        float shadow = 1.0;
        int slot = (int)gLights[i].cone.z;
        if (slot >= 0) shadow = spotShadowFactor(slot, worldPos, s.N);
        int pslot = (int)gLights[i].cone.w;
        if (pslot >= 0)
            shadow = pointShadowFactor(pslot, worldPos, s.N, gLights[i].posRange.xyz);
        shadow *= 1.0 - gHood.w * smoothstep(.10, .45, dot(L, gHood.xyz)) * .92;
        if (shadow <= 0.0) continue;

        sum += directLight(s, L, gLights[i].color.rgb * gLights[i].color.w, shadow) * atten;
    }
    return sum * seen;
}

// --------------------------------------------------------------------- IBL --
// Rough surfaces should not take a sharp reflection of the sky through a crease
// that the diffuse AO already darkened. Lagarde's approximation, which folds
// roughness in so that mirrors stay unoccluded.
float specularAO(float NoV, float ao, float roughness)
{
    return saturate(pow(NoV + ao, exp2(-16.0 * roughness - 1.0)) - 1.0 + ao);
}

// The mirror ray is the right lookup only for a smooth surface. A rough lobe
// is centred closer to the normal, so sampling the mirror direction makes
// concrete and cloth reflect the horizon when they should be reflecting the
// sky above them. Frostbite's dominant direction, exact at roughness 0.
float3 specularDominantDir(float3 N, float3 R, float roughness)
{
    float smoothness = saturate(1.0 - roughness);
    float factor = smoothness * (sqrt(smoothness) + roughness);
    return normalize(lerp(N, R, factor));
}

float3 streetMirror(float3 wpos, float3 R, float lod, float crisp);

// What the ray found in the mirror of this pixel, in place of the captured sky
// and the invented street. w is how far to believe it: the ray went out for the
// roughness the prepass wrote, and a rougher layer of the same pixel is not it.
float4 rtMirror(float3 worldPos, float roughness)
{
    int3 px;
    if (!rtOn(RT_MIRROR) || !rtPixelOf(worldPos, px)) return 0.0;
    const float4 m = rtLight(px.xy, 0);
    if (m.a < 1.0) return 0.0;
    const float traced = m.a - 1.0;
    return float4(m.rgb, (1.0 - smoothstep(0.26, 0.38, traced)) * (1.0 - smoothstep(0.12, 0.28, abs(traced - roughness))));
}

float3 evalIBL(Surface s, float3 worldPos)
{
    float NoV = saturate(dot(s.N, s.V));
    float3 R  = reflect(-s.V, s.N);

    float3 irradiance = gIrradiance.SampleLevel(gIblSamp, s.N, 0).rgb;

    // Split sum, then the multi-scatter term the single integral left on the
    // table (Fdez-Aguera). FssEss is one bounce. Ess is that same integral
    // for a perfect mirror, so 1-Ess is the energy that bounced again.
    float  lod = s.roughness * max(gIblParams.x - 1.0, 0.0);
    float3 Rd  = specularDominantDir(s.N, R, s.roughness);
    float3 pre = gSpecular.SampleLevel(gIblSamp, Rd, lod).rgb;
    // Not on skin: sweat is a patchy film, and the walls came and went in it like blotches and scratches.
    if (s.sss <= 0.0 && s.roughness < 0.34 && gCamFwd.w > 0.01)
        pre = lerp(streetMirror(worldPos, Rd, lod, 0.3), pre, smoothstep(0.20, 0.34, s.roughness));
    float occlusion = specularAO(NoV, s.ao, s.roughness);
    [branch] if (gRt.x > 0.5)
    {
        int3 px;
        if (rtOn(RT_AMBIENT) && rtPixelOf(worldPos, px))
        {
            const float3 all = rtLight(px.xy, 2).rgb;
            irradiance *= all;
            // A rough surface mirrors the same half of the world it gathers from.
            pre *= lerp(1.0, all, smoothstep(0.10, 0.60, s.roughness) * 0.85);
        }
        const float4 m = s.sss > 0.0 ? (float4)0.0 : rtMirror(worldPos, s.roughness);
        pre = lerp(pre, m.rgb / max(gIblParams.y, 1e-3), m.a);
        occlusion = lerp(occlusion, 1.0, m.a);
    }
    float3 f0  = f0Of(s);
    float2 dfg = gBrdfLut.SampleLevel(gIblSamp, float2(NoV, s.roughness), 0).rg;
    float3 FssEss = f0 * dfg.x + dfg.y;
    float  Ess = saturate(dfg.x + dfg.y);
    float  Ems = 1.0 - Ess;
    float3 Favg = f0 + (1.0 - f0) * (1.0 / 21.0);
    float3 Fms = FssEss * Favg / max(1.0 - Favg * Ems, 1e-4);
    float3 specAlbedo = FssEss + Fms * Ems;
    float3 specular = pre * specAlbedo;

    // Whatever the specular lobe already carried away is not also diffuse.
    // Without this a glossy dielectric keeps a full sky diffuse AND a full
    // sky reflection, and the edge goes milky instead of dark-body-plus-glint.
    float3 kD = saturate(1.0 - specAlbedo);
    float3 diffuse = diffuseColorOf(s) * irradiance * (s.ao * kD);

    return (diffuse + specular * occlusion) * gIblParams.y;
}

// -------------------------------------------------------------- detail -----
// Procedural detail maps, one slice per material class (see Textures.cpp).
//   rg  tangent space normal xy      b  roughness delta      a  cavity
Texture2DArray gDetail     : register(t4);
SamplerState   gDetailSamp : register(s2);

// Perturbs the shading normal and modulates roughness and occlusion from the
// detail map. This is where a lofted tube stops reading as a tube: the geometry
// has no micro structure at all, so every crease, pore and thread on the whole
// character comes from here.
float3 applyDetail(float3 N, float3 T, float handedness, float2 uv,
                   float slice, float tiles, float strength,
                   inout float roughness, inout float ao)
{
    if (strength <= 0.0) return N;

    float4 d = gDetail.Sample(gDetailSamp, float3(uv * tiles, slice));

    // Gram-Schmidt: normals are recomputed after the mesh is lofted, so the
    // stored tangent is not exactly perpendicular to the one being shaded with.
    T = normalize(T - N * dot(N, T));
    float3 B = cross(N, T) * handedness;

    float2 nxy = (d.rg * 2.0 - 1.0) * strength;
    float  nz  = sqrt(saturate(1.0 - dot(nxy, nxy)));
    float3 Nd  = normalize(nxy.x * T + nxy.y * B + nz * N);

    roughness = saturate(roughness + (d.b - 0.5) * 0.45 * strength);
    ao       *= lerp(1.0, d.a, strength);
    return Nd;
}

// ---- scanned surfaces ----
// A photographed surface, three textures wide: colour, tangent space normal,
// and occlusion/roughness/metalness packed into one. They sit here rather than
// beside gDetail because they replace it rather than extend it - a surface that
// has a real roughness map has no business also being given a procedural one.
Texture2D gSurfAlbedo : register(t10);
Texture2D gSurfNormal : register(t11);
Texture2D gSurfOrm    : register(t12);

// Returns the perturbed normal and folds the rest into the values passed in.
// `uv` is in METRES, the same as the detail path, so one surface keeps its real
// world scale across a mesh of any size.
//
// Architectural finishes get a second scale of variation, independent of
// the tile. Sample it in world metres so neighbouring parts share stains.
float finishNoise(float2 uv)
{
    float2 p = floor(uv);
    float2 t = frac(uv);
    t = t*t*(3.0 - 2.0*t);
    float a = lerp(weatherHash(p), weatherHash(p + float2(1,0)), t.x);
    float b = lerp(weatherHash(p + float2(0,1)), weatherHash(p + 1.0), t.x);
    return lerp(a, b, t.y);
}
float finishFbm(float2 p)
{
    return finishNoise(p) * 0.55 + finishNoise(p * 2.3 + 17.0) * 0.30
         + finishNoise(p * 5.1 + 41.0) * 0.15;
}

// What a street does to its own surfaces, at scales no tile can hold. Rain
// draws soot down a wall in streaks, traffic splashes its foot, and paving
// collects drinks, oil and chewing gum. In world metres, so it never repeats
// with the tile and runs on across neighbouring blocks.
void streetWear(float3 N, float3 wpos, inout float3 base, inout float roughness)
{
    float dist = distance(gCamPos.xyz, wpos);
    if (abs(N.y) < 0.5)
    {
        float u = dot(wpos.xz, float2(N.z, -N.x));
        float y = wpos.y;
        float broad = finishFbm(float2(u * 0.21, y * 0.12));
        // Every streak starts at a height of its own, or the noise shows its squares.
        float drip = y + 3.1 * finishNoise(float2(u * 13.0, 0.5)) + 1.3 * finishNoise(float2(u * 41.0, 7.5));
        float runs = finishNoise(float2(u * 2.7, drip * 0.15))
                   * finishNoise(float2(u * 8.3 + 5.0, drip * 0.27 + 3.0))
                   * (0.68 + 0.60 * finishNoise(float2(u * 34.0 + 9.0, drip * 0.55 + 7.0)));
        float foot = exp(-max(y, 0.0) * 1.7)
                   * (0.45 + finishNoise(float2(u * 1.9, y * 2.6)));
        base *= lerp(1.10, 0.80, smoothstep(0.28, 0.74, broad));
        base *= 1.0 - 0.34 * smoothstep(0.24, 0.62, runs);
        base = lerp(base, dot(base, float3(0.3, 0.5, 0.2)) * float3(0.50, 0.45, 0.39),
                    saturate(foot) * 0.62);
        return;
    }
    float2 p = wpos.xz;
    float broad = finishFbm(p * 0.17);
    base *= lerp(0.86, 0.60, smoothstep(0.26, 0.76, broad));

    float spill = finishFbm(p * 0.83 + 31.0);
    float s = smoothstep(0.66, 0.76, spill);
    base *= 1.0 - 0.30 * s;
    roughness = saturate(roughness - 0.14 * s);

    float near = 1.0 - smoothstep(14.0, 30.0, dist);
    if (near > 0.0)
    {
        float2 cell = floor(p * 1.7);
        float h = weatherHash(cell + 3.7);
        if (h > 0.70)
        {
            float2 at = float2(weatherHash(cell + 11.0), weatherHash(cell + 29.0)) * 0.6 + 0.2;
            float r = 0.012 + 0.017 * weatherHash(cell + 53.0);
            float2 o = (frac(p * 1.7) - at) / 1.7;
            float rim = r * (0.86 + 0.28 * finishNoise(p * 90.0));
            float gum = (1.0 - smoothstep(rim * 0.72, rim, length(o))) * near;
            base = lerp(base, base * 0.40 + 0.012, gum * 0.85);
            roughness = lerp(roughness, 0.62, gum);
        }
    }
}

// The road between its kerbs. `road` is what RoadsRender put in the vertex
// colour: metres from the centre line, and the lane width (0 on a junction).
// Returns how much of a crack is here, for the paint that lies over it.
float wanderLine(float2 q, float freq, float widthM)
{
    // Where a noise crosses its middle is a line that wanders; dividing by the
    // slope makes it one width all the way instead of pooling where it is flat.
    const float e = 0.12;
    float n = finishNoise(q * freq);
    float2 g = float2(finishNoise((q + float2(e, 0)) * freq) - n,
                      finishNoise((q + float2(0, e)) * freq) - n) / e;
    float d = abs(n - 0.5) / max(length(g), 0.50 * freq);
    return 1.0 - smoothstep(widthM * 0.5, widthM * 1.3, d);
}

float roadWear(float3 wpos, float2 road, inout float3 base, inout float roughness, inout float ao)
{
    float2 p = wpos.xz;
    base = lerp(dot(base, float3(0.3, 0.5, 0.2)).xxx, base, 0.35) * float3(1.66, 1.60, 1.52);

    float broad = finishFbm(p * 0.09 + 5.0);
    base *= lerp(1.18, 0.78, smoothstep(0.28, 0.72, broad));

    if (road.y > 0.5)
    {
        // Tyres polish two tracks in every lane and leave the grit between
        // them; engines drip down the middle.
        float lane = frac(road.x / road.y + 100.0);
        float off = abs(lane - 0.5) * road.y;
        float wobble = (finishNoise(p * 0.21) - 0.5) * 0.35;
        float t = (off - 0.86 + wobble * 0.4) / 0.30;
        float track = exp(-t * t) * (0.55 + 0.7 * finishNoise(p * 0.37 + 9.0));
        base *= 1.0 + 0.20 * track;
        roughness -= 0.10 * track;
        float o = (off + wobble * 0.3) / 0.27;
        float oil = exp(-o * o) * smoothstep(0.34, 0.72, finishFbm(p * 0.55 + 3.0));
        base *= 1.0 - 0.42 * oil;
        roughness -= 0.10 * oil;
    }

    // Trenches cut and filled again: a rectangle of newer, darker mix with a
    // bead of tar round it.
    float2 cell = floor(p / float2(7.3, 9.1));
    float h = weatherHash(cell + 71.0);
    if (h > 0.66)
    {
        float2 size = float2(0.7 + 1.9 * weatherHash(cell + 13.0), 0.8 + 2.6 * weatherHash(cell + 29.0));
        float2 at = (frac(p / float2(7.3, 9.1)) - 0.5) * float2(7.3, 9.1)
                  - (float2(weatherHash(cell + 5.0), weatherHash(cell + 41.0)) - 0.5) * 1.6;
        float2 q = abs(at) - size * 0.5 + (finishNoise(p * 3.1) - 0.5) * 0.05;
        float edge = max(q.x, q.y);
        float inside = 1.0 - smoothstep(-0.02, 0.0, edge);
        base *= lerp(1.0, lerp(0.62, 0.84, weatherHash(cell + 97.0)), inside);
        roughness += 0.05 * inside;
        float bead = 1.0 - smoothstep(0.018, 0.040, abs(edge));
        base = lerp(base, float3(0.020, 0.020, 0.022), bead * 0.8);
        roughness = lerp(roughness, 0.42, bead * 0.8);
    }

    // Cracks wander where a noise crosses its middle; the wide ones have been
    // sealed with tar, which shines.
    float dist = distance(gCamPos.xyz, wpos);
    float crack = 0.0, thin = 0.0;
    float field = smoothstep(0.42, 0.60, finishNoise(p * 0.07 + 20.0)) * saturate(1.0 - dist / 70.0);
    if (field > 0.01)
    {
        float2 q = p + (float2(finishNoise(p * 1.7), finishNoise(p * 1.7 + 37.0)) - 0.5) * 0.24
                     + (float2(finishNoise(p * 7.0), finishNoise(p * 7.0 + 19.0)) - 0.5) * 0.07;
        crack = wanderLine(q + 60.0, 0.31, 0.013 + dist * 0.0011) * field;
        base = lerp(base, float3(0.030, 0.030, 0.032), crack * 0.70);
        roughness = lerp(roughness, 0.48, crack * 0.7);
    }
    float worn = smoothstep(0.48, 0.66, finishNoise(p * 0.19 + 77.0)) * saturate(1.0 - dist / 24.0);
    if (worn > 0.01)
    {
        float2 q = p + (float2(finishNoise(p * 9.0), finishNoise(p * 9.0 + 37.0)) - 0.5) * 0.09;
        thin = max(wanderLine(q + 11.0, 1.1, 0.005 + dist * 0.0006),
                   wanderLine(q + 83.0, 1.9, 0.004 + dist * 0.0006)) * worn;
        base *= 1.0 - 0.60 * thin;
        ao *= 1.0 - 0.35 * thin;
    }
    return max(crack, thin * 0.8);
}

// What wind and water leave where a floor ends: soot and dust against a wall, silt in
// the gutter. `amount` falls to nothing away from the edge and the noise tears it, so
// no line is left where it stops.
void edgeDirt(float3 wpos, float amount, inout float3 base, inout float roughness, inout float ao)
{
    float2 p = wpos.xz;
    float dist = distance(gCamPos.xyz, wpos);
    float torn = finishFbm(p * 1.9 + 31.0) * 0.62 + finishFbm(p * 8.3 + 5.0) * 0.38;
    float cover = smoothstep(0.34, 0.86, amount * 0.86 + (torn - 0.5) * 1.05 + 0.08) * saturate(amount * 7.0);
    float grain = lerp(finishNoise(p * 71.0) * 0.6 + finishNoise(p * 160.0) * 0.4, 0.5, saturate(dist / 22.0));
    float dusty = finishNoise(p * 0.55 + 7.0);
    float3 dirt = lerp(float3(0.036, 0.032, 0.027), float3(0.115, 0.102, 0.083), dusty * dusty) * (0.62 + 0.76 * grain);
    base = lerp(base, dirt, cover * 0.80);
    base *= 1.0 - 0.22 * amount;                        // and a little lies everywhere near it
    // Crumbs of mortar and grit, only close to
    float crumb = smoothstep(0.80, 0.90, finishNoise(p * 38.0 + 3.0)) * cover * saturate(1.0 - dist / 12.0);
    base = lerp(base, float3(0.20, 0.185, 0.16), crumb * 0.55);
    roughness = lerp(roughness, 0.95, cover);
    ao *= 1.0 - 0.30 * amount * amount;
}

// How much of a road marking is still there. Traffic takes it off the high
// stones first, then in flakes, and tyres drag dirt across what is left.
float paintLeft(float3 wpos)
{
    float2 p = wpos.xz;
    float dist = distance(gCamPos.xyz, wpos);
    float grit = finishNoise(p * 46.0) * 0.55 + finishNoise(p * 113.0) * 0.45;
    grit = lerp(grit, 0.5, saturate(dist / 30.0));
    float flakes = finishFbm(p * 2.6 + 13.0);
    float worn = finishNoise(p * 0.33 + 90.0);
    float left = 0.30 + 0.95 * flakes + 0.42 * grit - 0.62 * worn;
    return smoothstep(0.36, 0.52, left);
}

// What stands across the street, as a smooth thing sees it. The environment
// capture is one sky for the whole map; a window or a car door is in a street,
// and most of what it mirrors is the building opposite. The facade is a guess -
// brick, a grid of panes - but it has edges in the right places and it moves
// as the eye does. gCamFwd.w is how built up the district is.
float3 streetMirror(float3 wpos, float3 R, float lod, float crisp)
{
    [branch] if (rtOn(RT_MIRROR))
    {
        const float4 m = rtMirror(wpos, 0.08);
        if (m.a > 0.5) return m.rgb / max(gIblParams.y, 1e-3);
    }
    float3 sky = gSpecular.SampleLevel(gIblSamp, R, lod).rgb;
    float city = gCamFwd.w;
    if (city <= 0.01 || R.y < -0.55) return sky;

    float run = max(length(R.xz), 0.02);
    float2 dir = R.xz / run;
    float reach = lerp(40.0, 23.0, city);
    float y = wpos.y + R.y / run * reach;
    float2 q = wpos.xz + dir * reach;
    float along = abs(dir.x) > abs(dir.y) ? q.y : q.x;
    float block = floor(along / 19.0);
    float side = floor((abs(dir.x) > abs(dir.y) ? dir.x : dir.y) * 0.5 + 0.5) * 31.0;
    float seed = weatherHash(float2(block, side));
    float height = lerp(9.0, 26.0 + 44.0 * seed, city);
    float soft = lerp(6.0, 0.60, crisp);
    float wall = (1.0 - smoothstep(height - soft, height + soft, y)) * smoothstep(-1.0, 0.6, y);
    if (wall <= 0.001) return sky;

    float lit = saturate(dot(-dir, gLightDir.xz)) * gLightColor.w * smoothstep(8.0, 30.0, y);
    float tone = 0.11 + 0.17 * weatherHash(float2(block, side + 7.0));
    float3 brick = tone * lerp(float3(1.12, 0.95, 0.80), float3(0.92, 0.98, 1.04),
                               weatherHash(float2(block, side + 13.0)));
    float3 face = brick * (gSky.rgb * 0.42 + gLightColor.rgb * lit * 0.26);
    float2 grid = float2(along / 2.3, y / 3.4);
    float2 f = abs(frac(grid) - 0.5);
    float pane = (1.0 - smoothstep(0.27, 0.30 + 0.16 * (1.2 - crisp), f.x))
               * (1.0 - smoothstep(0.25, 0.29 + 0.16 * (1.2 - crisp), f.y));
    float room = weatherHash(floor(grid) + side);
    float3 glass = gSky.rgb * (0.05 + 0.20 * room * room) * (0.65 + 0.7 * frac(grid.y))
                 + float3(1.0, 0.72, 0.42) * gFog.w * step(0.58, room) * 0.26;
    face = lerp(face, glass, pane * lerp(0.55, 1.0, crisp));
    return lerp(sky, face, wall);
}

// What the relief of the wall itself keeps the sun off, 0..1. Set by
// applySurface and by a recessed window, read by shadeSurface.
static float gReliefSun = 1.0;

// Where in the tile this brick or block is taken from: any other one that fits
// the bond. Joints stay in line and no two stretches of a wall are alike.
float2 bondShift(float2 st)
{
    float across = abs(gDetailParams.x), rows = gDetailParams.y;
    if (across < 0.5) return 0.0;
    float row = floor(st.y * rows);
    float every = 2.0;
    if (gDetailParams.x < 0.0)
    {
        every = 6.0;
        if (row - 6.0 * floor(row / 6.0) > 4.5) across *= 2.0;
    }
    float col = floor(st.x * across + 0.5 * (row - 2.0 * floor(row * 0.5)));
    float h = weatherHash(float2(col, row) + floor(gWorld[3].xz) * 0.37);
    float k = weatherHash(float2(row, col) * 1.31 + 19.7);
    return float2(floor(h * across) / across, floor(k * rows / every) * every / rows);
}

// Walks the eye's ray into the height map, then the sun's ray out of it. `st`
// comes back where the ray lands; `shift` is the unit it landed on.
void walkRelief(float3 N, float3 T, float3 B, float3 wpos, float dist, float lod, float bonded,
                inout float2 st, inout float2 shift)
{
    float near = 1.0 - smoothstep(16.0, 26.0, dist);
    float deep = gDetailParams.z * gSurface.x * 1.25 * near;       // in tiles
    float3 V = (gCamPos.xyz - wpos) / max(dist, 1e-4);
    float vn = saturate(dot(V, N));
    float2 into = -float2(dot(V, T), dot(V, B)) / max(vn, 0.22) * deep;
    int steps = (int)lerp(18.0, 8.0, vn);
    float layer = 1.0 / steps, ray = 1.0, before = 1.0, here = 1.0;
    float2 p = st;
    [loop] for (int i = 0; i < steps; ++i)
    {
        shift = bondShift(p) * bonded;
        here = gSurfNormal.SampleLevel(gDetailSamp, p + shift, lod).a;
        if (here >= ray) break;
        before = here;
        ray -= layer;
        p += into * layer;
    }
    // Between the last two steps, where the two lines cross.
    float over = max(here - ray, 0.0), under = max(ray + layer - before, 0.0);
    float back = ray < 1.0 ? over / max(over + under, 1e-4) : 0.0;
    p -= into * layer * back;
    ray = min(ray + layer * back, 1.0);
    st = p;
    shift = bondShift(p) * bonded;

    float3 L = gLightDir.xyz;
    float ln = dot(L, N);
    [branch] if (ln > 0.02)
    {
        float2 out2 = float2(dot(L, T), dot(L, B)) / max(ln, 0.12) * deep;
        float rise = (1.0 - ray) / 6.0, block = 0.0;
        [loop] for (int k = 1; k <= 5; ++k)
        {
            float2 q = p + out2 * rise * k;
            float h = gSurfNormal.SampleLevel(gDetailSamp, q + bondShift(q) * bonded, lod).a;
            block = max(block, h - (ray + rise * k) - 0.02);
        }
        gReliefSun *= 1.0 - saturate(block * 9.0) * 0.92 * near;
    }
}

// `gx`, `gy`: how the surface coordinates change across a pixel, before anybody
// bent them.
float3 applySurface(float3 N, float3 T, float handedness, float2 uv, float2 gx, float2 gy, float3 wpos,
                    inout float3 baseColor, inout float roughness,
                    inout float metallic, inout float ao)
{
    if (gSurface.z < 0.5) return N;
    float2 st = uv * gSurface.x;
    gx *= gSurface.x;
    gy *= gSurface.x;
    int maps = (int)(gSurface.w + 0.5);
    // Gram-Schmidt for the same reason the detail path does it: the stored
    // tangent is not exactly perpendicular to the normal being shaded with.
    T = normalize(T - N * dot(N, T));
    float3 B = cross(N, T) * handedness;
    if (maps & 256)
    {
        float dist = distance(gCamPos.xyz, wpos);
        // A brick smaller than a pixel must not be drawn at random: it would
        // shimmer. By then the tile is an even tone and its repeat is not seen.
        float foot = max(length(gx), length(gy)) * max(abs(gDetailParams.x), gDetailParams.y);
        float bonded = foot < 0.55 ? 1.0 : 0.0;
        float2 shift = bondShift(st) * bonded;
        [branch] if (dist < 26.0)
        {
            uint w, h;
            gSurfNormal.GetDimensions(w, h);
            float lod = max(0.0, log2(max(min(length(gx), length(gy)), 1e-7) * w));
            walkRelief(N, T, B, wpos, dist, lod, bonded, st, shift);
        }
        [branch] if (abs(gDetailParams.x) > 0.5)
        {
            // Where a wall was rebuilt the bricks come from another load. The
            // edge of such a place runs along the joints. Whole units only.
            float2 many = float2(abs(gDetailParams.x), gDetailParams.y);
            float2 unit = floor(st * many + float2(0.5 * frac(floor(st.y * many.y) * 0.5) * 2.0, 0.0));
            float2 at = unit / many / gSurface.x + gWorld[3].xz * 0.71;
            float load = finishNoise(at * float2(0.33, 0.41)) + 0.16 * (weatherHash(unit + 3.3) - 0.5);
            float other = smoothstep(0.60, 0.66, load);
            baseColor *= lerp(1.0, float3(0.80, 0.83, 0.87), other);
            baseColor *= 1.0 + 0.10 * bonded * (weatherHash(unit * 1.7 + 8.1) - 0.5);
        }
        st += shift;
    }
    bool modulate = gSurface.z > 1.5;
    float mean = max(gSurface.z - 2.0, 0.005);
    // The repeat sampler has anisotropy enabled. Let it see the full
    // footprint at glancing angles and in the distance. Clamping to mip
    // 1.5 on distant buildings made brick joints flicker as the camera moved.
    if (maps & 1)
    {
        float3 c = gSurfAlbedo.SampleGrad(gDetailSamp, st, gx, gy).rgb;
        if (maps & 32) baseColor *= lerp(1.0, clamp(c / mean, 0.3, 2.0), 0.55);
        else baseColor = modulate ? baseColor * clamp(c / mean, 0.18, 3.0) : c;
        if (maps & 8)
        {
            // Vary the light behind the panes, keeping frames unchanged.
            // CityRender offsets each pane by a whole repeat. This keeps
            // variation stable per room even when all buildings share a draw.
            float variation = weatherHash(gWorld[3].xz + gWorld[3].y + floor(uv));
            float glass = saturate((c.b - c.r) * 15.0);
            float3 room = lerp(float3(.48,.54,.64), float3(1.62,1.49,1.31), variation);
            if (variation > .84) room *= float3(1.68, 1.10, .65);
            baseColor *= lerp(1.0, room, glass);
        }
        if (maps & 64)
        {
            // Below, once the map has said how rough the surface is.
        }
        else if (maps & 16)
        {
            float2 p = wpos.xz + wpos.y * float2(0.47, 0.79);
            float patch = finishNoise(p * 0.34);
            float damp = (1.0 - abs(N.y)) * (1.0 - smoothstep(0.0, 1.4, wpos.y))
                       * finishNoise(wpos.xz * 1.25);
            baseColor *= lerp(0.83, 1.13, patch) * (1.0 - 0.45*damp);
        }
    }

    if (maps & 4)
    {
        float3 orm = gSurfOrm.SampleGrad(gDetailSamp, st, gx, gy).rgb;
        ao *= orm.r;
        // The map replaces the material's roughness rather than nudging it. A
        // scan measured this surface; the number in the material was a guess.
        roughness = orm.g;
        metallic = max(metallic, orm.b);
    }
    // A mip averages the bumps away and leaves the polish of the flat it made
    // of them: far walls and roads then shine like wet slate. The relief that
    // can no longer be seen has to go into the roughness.
    if ((maps & 2) && !(maps & 8))
        roughness += (1.0 - roughness) * 0.42
                   * smoothstep(1.5, 6.0, gSurfNormal.CalculateLevelOfDetailUnclamped(gDetailSamp, uv * gSurface.x));
    if ((maps & 64) && !(maps & 128)) streetWear(N, wpos, baseColor, roughness);

    if (maps & 2)
    {
        float2 nxy = (gSurfNormal.SampleGrad(gDetailSamp, st, gx, gy).rg * 2.0 - 1.0) * gSurface.y;
        float  nz  = sqrt(saturate(1.0 - dot(nxy, nxy)));
        N = normalize(nxy.x * T + nxy.y * B + nz * N);
    }
    return N;
}


// A model with its own unwrap: every texel belongs to exactly one place on it.
// Three things the tiling path does would be wrong here. The UV is 0..1 and not
// metres, so nothing may rescale it. The colour is the colour - there is nothing
// to modulate. And the mip is capped only where neighbouring charts of the atlas
// would start to bleed into each other, not where a brick joint stops being seen.
// A NEGATIVE tiling rate on the surface is what selects this.
float3 applyUniqueSurface(float3 N, float3 T, float handedness, float2 uv,
                          inout float3 baseColor, inout float roughness,
                          inout float metallic, inout float ao)
{
    int maps = (int)(gSurface.w + 0.5);
    float lod = min(gSurfAlbedo.CalculateLevelOfDetail(gDetailSamp, uv), 4.0);
    if (maps & 1) baseColor = gSurfAlbedo.SampleLevel(gDetailSamp, uv, lod).rgb;
    if (maps & 4)
    {
        float3 orm = gSurfOrm.SampleLevel(gDetailSamp, uv, lod).rgb;
        ao *= orm.r;
        roughness = orm.g;
        metallic = orm.b;
    }
    if (maps & 2)
    {
        T = normalize(T - N * dot(N, T));
        float3 B = cross(N, T) * handedness;
        float2 nxy = (gSurfNormal.SampleLevel(gDetailSamp, uv, lod).rg * 2.0 - 1.0) * gSurface.y;
        float  nz  = sqrt(saturate(1.0 - dot(nxy, nxy)));
        N = normalize(nxy.x * T + nxy.y * B + nz * N);
    }
    return N;
}

// The same three maps again, but as ARRAYS indexed by material slice. This is
// how the character wears real surfaces: it is one mesh and one draw call, and
// every vertex already carries which material it is, so a scan per slice costs
// one array index rather than splitting the body into five meshes.
Texture2DArray gSliceAlbedo : register(t13);
Texture2DArray gSliceNormal : register(t14);
Texture2DArray gSliceOrm    : register(t15);

float3 applySliceSurface(float3 N, float3 T, float handedness, float2 uv, int slice,
                         inout float3 baseColor, inout float roughness,
                         inout float metallic, inout float ao, bool replaceColor)
{
    float4 p = gSlice[slice];
    int maps = (int)(p.z + 0.5);
    if (maps == 0) return N;

    float3 st = float3(uv * p.x, (float)slice);

    // The array is indexed per material. Use explicit gradients so a
    // neighbouring triangle with another material cannot change the mip.
    float2 dx = ddx(uv)*p.x, dy = ddy(uv)*p.x;
    if (maps & 1)
    {
        float3 alb = gSliceAlbedo.SampleGrad(gDetailSamp, st, dx, dy).rgb;
        if (replaceColor && !(maps & 8))
            baseColor = alb;
        else
            baseColor *= clamp(alb / max(p.w, 0.005), 0.55, 1.65);
    }

    if (maps & 4)
    {
        float3 orm = gSliceOrm.SampleGrad(gDetailSamp, st, dx, dy).rgb;
        ao *= orm.r;
        roughness = orm.g;
        metallic = max(metallic, orm.b);
    }

    if (maps & 2)
    {
        T = normalize(T - N * dot(N, T));
        float3 B = cross(N, T) * handedness;
        float2 nxy = (gSliceNormal.SampleGrad(gDetailSamp, st, dx, dy).rg * 2.0 - 1.0) * p.y;
        float  nz  = sqrt(saturate(1.0 - dot(nxy, nxy)));
        N = normalize(nxy.x * T + nxy.y * B + nz * N);
    }
    return N;
}

// ------------------------------------------------------------ the shading ---
// One entry point for every opaque surface in the engine. The old version took
// a specular power and an amount; this one takes the material, and the ambient
// it adds is the actual sky rather than a hemisphere guess.
// Set before shadeSurface() by whoever draws skin: the normal without pores. Zero: the shading normal serves.
static float3 gFleshN = 0;

float3 shadeSurface(float3 N, float3 worldPos, float3 baseColor,
                    float roughness, float metallic, float ao, float2 pixel,
                    float sss)
{
    // Ambient occlusion multiplies the sky term; the contact shadow multiplies
    // the sun. They are deliberately not the same channel - occluding direct
    // light with AO is the classic mistake that makes a scene look muddy.
    float2 screen = gScreenAO.Load(int3((int2)pixel, 0)).rg;
    ao *= screen.r;

    Surface s = makeSurface(N, worldPos, baseColor, roughness, metallic, ao);
    s.sss = saturate(sss);
    s.soft = saturate(sss - 1.0);
    if (s.sss > 0.0) {
        if (dot(gFleshN, gFleshN) > .5) {
            s.Ns = gFleshN;
            s.curvature = length(fwidth(gFleshN)) / max(length(fwidth(worldPos)), 1e-5);
        }
        // Light bounces about in a fold of pale flesh: the fold is not as dark as its opening says.
        float a = s.ao, rho = saturate(dot(baseColor, float3(.2126,.7152,.0722)));
        s.ao = max(a, ((a*(2.0404*rho-.3324) + (-4.7951*rho+.6417))*a + (2.7552*rho+.6903))*a);
    }

    float ndl = saturate(dot(s.N, gLightDir.xyz));
    float sh  = shadowFactor(worldPos, s.N, ndl) * screen.g * gReliefSun;

    float3 c = directLight(s, gLightDir.xyz, gLightColor.rgb, sh);
    c += evalIBL(s, worldPos);
    // Lamps are not the sky. Ambient occlusion is "how much sky is blocked";
    // multiplying a headlight by it is what muddies a night street. Their own
    // shadow maps already decide whether the lamp reaches this pixel.
    c += evalPunctualLights(s, worldPos);

    // Lightning: a flat, shadowless burst from above. Not a light in the BRDF
    // sense - it is over in two frames and reads as a flash, not a source.
    c += diffuseColorOf(s) * gWet.z * float3(0.55, 0.60, 0.75)
       * (0.45 + 0.55 * saturate(s.N.y * 0.5 + 0.5));

    // If this surface is under the sea, the water above it has already filtered
    // the light that got here - and focused it into caustics on the way.
    c = applyWaterLight(c, worldPos, s.N, ndl * sh);

    return c;
}

// Lacquer over paint: a thin smooth dielectric that mirrors the street while
// the colour underneath stays soft. One rough lobe cannot be both, which is why
// a car painted with one looks moulded out of plastic.
float3 clearCoat(float3 under, float3 N, float3 worldPos, float ao, float2 pixel, float polish)
{
    float3 V = normalize(gCamPos.xyz - worldPos);
    float NoV = saturate(dot(N, V)) + 1e-4;
    float F = (0.065 + 0.935 * pow(1.0 - NoV, 4.5)) * polish;
    float3 env = streetMirror(worldPos, reflect(-V, N), 0.4, 0.45) * gIblParams.y;

    float3 L = gLightDir.xyz;
    float3 H = normalize(V + L);
    float NoL = saturate(dot(N, L));
    float3 sun = 0.0;
    if (NoL > 0.0)
    {
        const float a = 0.0100;                 // roughness 0.1
        float spec = D_GGX(saturate(dot(N, H)), a) * V_SmithGGXCorrelated(NoV, NoL, a)
                   * F_Schlick1(saturate(dot(L, H)), 0.045, 1.0);
        sun = gLightColor.rgb * min(spec, 60.0) * NoL * shadowFactor(worldPos, N, NoL)
            * gScreenAO.Load(int3((int2)pixel, 0)).g * polish;
    }
    return under * (1.0 - F) + env * F * specularAO(NoV, ao, 0.1) + sun;
}

#endif
