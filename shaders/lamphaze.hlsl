// =============================================================================
//  lamphaze.hlsl - the light of lamps on its way through the air.
//
//  Haze and rain scatter a little of every lamp towards the eye: a street lamp
//  stands in a cone, a neon sign in a breath of its colour, headlights have beams.
//  One full screen pass, added over the opaque picture and before the rain.
//
//  Along the eye's ray the light of a small lamp falls off with the square of the
//  distance, and that integral is an angle (Kulla and Fajardo's equiangular way):
//  four samples spread evenly in the angle carry the cone, the range and the air
//  in between, and the bright core close to the lamp costs no more than the rest.
// =============================================================================
#include "pbr.hlsli"

Texture2D gHazeGeo : register(t11);         // the depth prepass: a = view depth, 0 for the sky

struct VSOut { float4 clip : SV_POSITION; };

VSOut VSMain(uint vid : SV_VertexID)
{
    VSOut o;
    const float2 p = float2((vid << 1) & 2, vid & 2);
    o.clip = float4(p * 2.0 - 1.0, 0.0, 1.0);
    return o;
}

float hazeNoise(float2 p) { return frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715)))); }

float4 PSMain(VSOut i) : SV_Target
{
    float2 size; gHazeGeo.GetDimensions(size.x, size.y);
    const float2 ndc = float2(i.clip.x / size.x * 2.0 - 1.0, 1.0 - i.clip.y / size.y * 2.0);
    float3 d = gCamFwd.xyz + gCamRight.xyz * (ndc.x * gCamRight.w) + gCamUp.xyz * (ndc.y * gCamUp.w);
    const float len = length(d);
    d /= len;
    const float z = gHazeGeo.Load(int3((int2)i.clip.xy, 0)).a;
    const float end = z > 0.0 ? z * len : 180.0;

    // What the air takes per metre, and most of what it takes it only turns aside.
    const float sigma = gFog.z * exp(-max(gCamPos.y, 0.0) / 85.0);
    const float jitter = hazeNoise(i.clip.xy + 5.588238 * frac(gCamPos.w * 7.3) * 64.0);
    const float g = 0.45;                   // droplets throw light forward: a lamp looked at glows more

    float3 sum = 0.0;
    const int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    [loop] for (int k = 0; k < n; ++k)
    {
        const float3 to = gLights[k].posRange.xyz - gCamPos.xyz;
        const float range = gLights[k].posRange.w, b = dot(to, d);
        const float h2 = max(dot(to, to) - b * b, 0.0);
        if (h2 >= range * range) continue;
        const float chord = sqrt(range * range - h2);
        const float t0 = max(b - chord, 0.0), t1 = min(b + chord, end);
        if (t1 <= t0) continue;
        const float radius = max(gLights[k].cone.y - 1.0, 0.0);
        const float h = sqrt(h2 + radius * radius + 0.02);
        const float a0 = atan((t0 - b) / h), a1 = atan((t1 - b) / h);
        float along = 0.0;
        [loop] for (int s = 0; s < 4; ++s)
        {
            const float t = b + h * tan(lerp(a0, a1, (s + jitter) * 0.25));
            const float3 away = d * t - to;                      // from the lamp to this bit of air
            const float r2 = dot(away, away), r = sqrt(max(r2, 1e-6));
            const float u = saturate(r2 / (range * range)), w = saturate(1.0 - u * u);
            float part = w * w * exp(-sigma * t);
            if (gLights[k].cone.y > 0.5)
            {
                const float cd = dot(away, gLights[k].dirInner.xyz) / r, outer = gLights[k].cone.x;
                const float c = saturate((cd - outer) / max(gLights[k].dirInner.w - outer, 1e-4));
                part *= c * c;
            }
            const float cosine = -dot(away, d) / r;              // 1: it flew straight at the eye
            const float q = 1.0 + g * g - 2.0 * g * cosine;
            along += part * (1.0 - g * g) / (q * sqrt(q));
        }
        // Right in front of a headlight the sum runs away: there the beam is thicker than one
        // scattering, and the lens glares by itself. Each lamp is bent under a ceiling.
        // A beam that lies along the street gets a lower one than a lamp overhead: it crosses the
        // view at arm's length, and at the ceiling its cone was a white wedge over the car itself.
        const float lid = gLights[k].cone.y > 0.5 ? lerp(0.05, 0.3, saturate(abs(gLights[k].dirInner.y) * 2.0 - 0.5)) : 0.3;
        const float3 one = gLights[k].color.rgb * (gLights[k].color.w * along * 0.25 * (a1 - a0) / h * sigma * 0.9 / (4.0 * PM_PI));
        sum += one / (1.0 + dot(one, float3(0.2126, 0.7152, 0.0722)) / lid);
    }
    return float4(sum * (1.0 - saturate(gWaterParams.z)), 1.0);
}
