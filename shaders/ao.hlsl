// =============================================================================
//  ao.hlsl - ambient occlusion and contact shadows, from the depth prepass.
//
//  Both answer the same question - how much of something is blocked close to a
//  surface - and both are the reason a rendered object stops looking pasted
//  onto the background:
//
//    AO             how much of the sky reaches this point. Without it every
//                   crease, armpit and neck is lit exactly like open ground.
//    contact shadow  a short screen space ray towards the sun, catching the
//                   occluders a 2048 shadow map fitted to thirteen metres is
//                   far too coarse to resolve. This is what puts a foot ON the
//                   floor rather than above it.
//
//  Output: r = ambient occlusion, g = contact shadow. Both 1 = unoccluded.
// =============================================================================
#include "common.hlsli"

// b10, not b6: b6 is CBWater (common.hlsli). Binding the AO constants there
// left the scene pass reading them as the sea - 30% "under water" fog on
// every frame, since the contact length landed in gWaterParams.z.
cbuffer CBAO : register(b10)
{
    float4 gAOParams;   // x radius (m), y intensity, z contact length (m), w steps
    float4 gAOScreen;   // xy = 1/size, zw = size
};

// t0 belongs to the shadow map declared in common.hlsli, so these start at t2.
Texture2D           gPrepass    : register(t2);   // rg oct normal, b roughness, a depth
Texture2DMS<float4> gPrepassMS  : register(t3);
Texture2D           gAOSrc      : register(t4);   // for the blur pass
SamplerState        gPointClamp : register(s1);

struct VSOut
{
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD0;
};

VSOut VSFullscreen(uint vid : SV_VertexID)
{
    VSOut o;
    float2 p = float2((vid << 1) & 2, vid & 2);
    o.uv   = p;
    o.clip = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    return o;
}

// Sample 0 rather than an average. Averaging a silhouette would produce a depth
// that belongs to neither surface, and AO reacts to exactly that kind of false
// depth with a dark halo.
float4 PSResolve(VSOut i) : SV_Target
{
    return gPrepassMS.Load(int2(i.clip.xy), 0);
}

// The ray through a pixel, scaled so its forward component is exactly 1. Then
// world position is camera + ray * viewDepth, with no matrix inverse anywhere.
float3 rayThrough(float2 uv)
{
    float2 ndc = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    return gCamFwd.xyz + gCamRight.xyz * (ndc.x * gCamRight.w)
                       + gCamUp.xyz    * (ndc.y * gCamUp.w);
}

float3 worldAt(float2 uv, float viewZ) { return gCamPos.xyz + rayThrough(uv) * viewZ; }

float2 uvOf(float3 worldPos)
{
    float4 clip = mul(float4(worldPos, 1.0), gViewProj);
    float2 ndc = clip.xy / max(clip.w, 1e-6);
    return float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
}

// The normal arrives octahedral, to leave a channel for roughness.
float3 octDecode(float2 e)
{
    float3 n = float3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

float ign(float2 p)
{
    return frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715))));
}

// ------------------------------------------------------------------- HBAO ---
// Horizon based: walk outwards along a few screen directions and track the
// highest angle any sample subtends above the tangent plane. Everything above
// that horizon is blocked. Chosen over a hemisphere sampler because it needs no
// random kernel and degrades into a smooth gradient rather than into noise.
#define AO_DIRECTIONS 4
#define AO_STEPS      6

// Half a step of the 16 bit float the prepass keeps depth in: 2 mm at 4 to 8 metres.
float depthRounding(float z) { return asfloat(asuint(z) & 0x7F800000) * (1.0 / 2048.0); }

float computeAO(float2 uv, float3 N, float viewZ)
{
    const float radius = gAOParams.x;
    // Constant world radius means a shrinking screen radius with distance. Clamp
    // it, or distant geometry samples a single texel and the AO turns to noise.
    float screenRadius = min(radius / max(viewZ, 0.1) * 0.5, 0.12);

    float rot = ign(uv * gAOScreen.zw) * 6.2831853;
    float occlusion = 0.0;

    // How far P stands from the camera along its own normal, and how much of that is rounding.
    const float3 rayP = rayThrough(uv);
    const float alongP = dot(rayP, N), heightP = alongP * viewZ;
    const float roundP = abs(alongP) * depthRounding(viewZ);

    [unroll] for (int d = 0; d < AO_DIRECTIONS; ++d)
    {
        float a = rot + 6.2831853 * (float)d / (float)AO_DIRECTIONS;
        float2 dir = float2(cos(a), sin(a));

        float sinHorizon = 0.0;          // tangent plane, in sine of elevation
        [unroll] for (int s = 1; s <= AO_STEPS; ++s)
        {
            float t = (float)s / (float)AO_STEPS;
            float2 suv = uv + dir * screenRadius * t;
            if (any(suv < 0.0) || any(suv > 1.0)) break;

            // The depth belongs to the middle of its pixel: put the point there too.
            suv = (floor(suv * gAOScreen.zw) + 0.5) * gAOScreen.xy;

            float4 g = gPrepass.SampleLevel(gPointClamp, suv, 0);
            if (g.w <= 0.0) continue;                       // sky

            const float3 rayS = rayThrough(suv);
            float len = length(rayS * g.w - rayP * viewZ);
            if (len < 1e-4) continue;

            // Only what rises over the plane by more than the depths can be wrong by. Without this a bare
            // wall occludes itself, and the errors line up into thin arcs all over it.
            const float alongS = dot(rayS, N);
            const float rounding = roundP + abs(alongS) * depthRounding(g.w);
            float sinS = (alongS * g.w - heightP - rounding) / len;
            if (sinS > sinHorizon)
            {
                // Falloff so a distant wall does not occlude as hard as a
                // neighbouring fold, and so the horizon cannot jump on a
                // silhouette edge.
                float atten = saturate(1.0 - (len / radius) * (len / radius));
                occlusion += (sinS - sinHorizon) * atten;
                sinHorizon = sinS;
            }
        }
    }

    float ao = saturate(1.0 - occlusion / (float)AO_DIRECTIONS * gAOParams.y);
    return ao;
}

// -------------------------------------------------------- contact shadow ----
float computeContact(float2 uv, float3 P, float3 N, float viewZ)
{
    float3 L = gLightDir.xyz;
    if (dot(N, L) <= 0.02) return 1.0;

    const int   steps  = 12;
    const float length_ = gAOParams.z;
    // Offset along the normal, not along the ray: the surface must not shadow
    // itself at the very first step, and a normal offset scales correctly with
    // the angle between the surface and the light.
    float3 origin = P + N * 0.012;

    float jitter = ign(uv * gAOScreen.zw + 7.3);
    float occluded = 0.0;

    [unroll] for (int s = 1; s <= steps; ++s)
    {
        float t = (((float)s - 1.0 + jitter) / (float)steps) * length_;
        float3 sp = origin + L * t;
        float2 suv = uvOf(sp);
        if (any(suv < 0.0) || any(suv > 1.0)) break;

        float sampleZ = gPrepass.SampleLevel(gPointClamp, suv, 0).w;
        if (sampleZ <= 0.0) continue;

        float rayZ = dot(sp - gCamPos.xyz, gCamFwd.xyz);
        float diff = rayZ - sampleZ;

        // A thickness window: in front of the ray means no hit, and far behind
        // means the occluder is a separate object the ray passed beside, not
        // something it ran into.
        if (diff > 0.02 && diff < 0.35) { occluded = 1.0; break; }
    }
    return 1.0 - occluded;
}

float4 PSMain(VSOut i) : SV_Target
{
    float4 g = gPrepass.SampleLevel(gPointClamp, i.uv, 0);
    if (g.w <= 0.0) return float4(1.0, 1.0, 0.0, 1.0);      // sky: nothing to occlude

    float3 N = octDecode(g.rg);
    float3 P = worldAt(i.uv, g.w);

    return float4(computeAO(i.uv, N, g.w),
                  computeContact(i.uv, P, N, g.w), 0.0, 1.0);
}

// --------------------------------------------------------------- blur -------
// Depth aware, so the blur cannot drag occlusion across a silhouette. Separable
// would be cheaper but needs two targets; at this radius one pass is fine.
float4 PSBlur(VSOut i) : SV_Target
{
    float centreZ = gPrepass.SampleLevel(gPointClamp, i.uv, 0).w;
    if (centreZ <= 0.0) return float4(1.0, 1.0, 0.0, 1.0);

    float2 texel = gAOScreen.xy;
    float2 sum = 0.0;
    float  wsum = 0.0;

    [unroll] for (int y = -2; y <= 2; ++y)
    [unroll] for (int x = -2; x <= 2; ++x)
    {
        float2 suv = i.uv + float2(x, y) * texel;
        float z = gPrepass.SampleLevel(gPointClamp, suv, 0).w;
        if (z <= 0.0) continue;
        float w = saturate(1.0 - abs(z - centreZ) * 6.0);
        sum  += gAOSrc.SampleLevel(gPointClamp, suv, 0).rg * w;
        wsum += w;
    }
    return float4(wsum > 1e-4 ? sum / wsum : float2(1.0, 1.0), 0.0, 1.0);
}
