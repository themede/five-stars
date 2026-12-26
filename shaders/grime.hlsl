// Dirt lying over the finished city (src/world/NyGrime.h). A piece never shades anything:
// it says how much of the light that already came off the surface is left, and the blend
// multiplies. So it is wet, shadowed, lit by a lamp or lost in the fog together with what
// it lies on, and it costs a few noise lookups where it is and nothing where it is not.
#include "pbr.hlsli"

struct VSIn
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float3 col : COLOR;       // kind + half the seed, metres across, metres down
    float2 uv  : TEXCOORD1;   // metres from the corner
    float4 tan : TANGENT;     // x: how much lies here
};
struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    nointerpolation float3 what : TEXCOORD1;
    float4 at   : TEXCOORD2;  // metres in the piece, amount, how much of it the haze lets through
    nointerpolation float2 dir : TEXCOORD3;
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.wpos = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.what = i.col;
    // The haze in front of the wall is not dirty: only what came through it is dimmed. Pieces
    // are a few metres across, so the corners are enough to know it.
    float through = saturate(dot(applyFog(float3(1, 1, 1), o.wpos) - applyFog(float3(0, 0, 0), o.wpos), 0.3333));
    o.at = float4(i.uv, max(i.tan.x, 0.0), through);
    o.dir = i.nrm.xz;
    o.clip = mul(float4(o.wpos, 1.0), gViewProj);
    return o;
}

// How far off each kind is drawn, metres. Beyond it a piece is thrown out before any noise.
static const float kReach[7] = { 110.0, 110.0, 150.0, 80.0, 24.0, 60.0, 150.0 };

float4 PSMain(VSOut i) : SV_Target
{
    const int kind = (int)floor(i.what.x);
    const float seed = frac(i.what.x) * 2.0;
    const float2 size = i.what.yz, q = i.at.xy;
    const float dist = distance(gCamPos.xyz, i.wpos), lies = i.at.z;
    // Noise runs on in the world, so two pieces side by side are one.
    const float2 p = abs(i.dir.x) + abs(i.dir.y) > 0.5 ? float2(dot(i.wpos.xz, float2(i.dir.y, -i.dir.x)), i.wpos.y) : i.wpos.xz;
    const float reach = kReach[clamp(kind, 0, 6)];
    clip(min(reach - dist, lies - 0.004));
    float cover = 0.0;
    float3 left = 1.0;                                          // what the dirt lets through
    if (kind == 0)
    {
        float torn = finishFbm(p * 1.9 + 31.0) * 0.62 + finishFbm(p * 8.3 + 5.0) * 0.38;
        cover = smoothstep(0.30, 0.92, lies * 0.86 + (torn - 0.5) * 1.05 + 0.05) * saturate(lies * 6.0);
        float grain = lerp(finishNoise(p * 71.0) * 0.6 + finishNoise(p * 160.0) * 0.4, 0.5, saturate(dist / 22.0));
        left = lerp(float3(0.40, 0.375, 0.34), float3(0.66, 0.63, 0.58), finishNoise(p * 0.55 + 7.0)) * (0.80 + 0.40 * grain);
    }
    else if (kind == 1)
    {
        // Highest where it splashed most, drops above the solid part.
        float up = 1.0 - q.y / size.y;                          // 1 at the top edge
        float rise = finishFbm(float2(p.x * 1.7, 3.0)) * 0.7 + finishNoise(float2(p.x * 9.0, 8.0)) * 0.3;
        float body = 1.0 - smoothstep(rise * 0.45, rise * 1.05, up);
        float drops = smoothstep(0.62, 0.80, finishNoise(p * 27.0) * 0.6 + finishNoise(p * 61.0) * 0.4) * (1.0 - smoothstep(rise * 0.6, 1.0, up)) * saturate(1.0 - dist / 30.0);
        cover = saturate(body * (0.55 + 0.6 * finishFbm(p * float2(5.0, 7.0))) + 0.45 * drops) * lies * smoothstep(0.0, 0.10, 1.0 - up + 0.02) * smoothstep(0.0, 0.12, 1.0 - up);
        cover *= 1.0 - smoothstep(0.80, 1.0, up);
        left = float3(0.40, 0.365, 0.32);
    }
    else if (kind == 2)
    {
        // Every thread of water has its own start and its own length; the ends of a sill
        // drip most.
        float e = min(q.x, size.x - q.x);
        float wander = (finishNoise(float2(p.x * 3.0, q.y * 0.9 + seed * 40.0)) - 0.5) * 0.05;
        float x = p.x + wander;
        float broad = finishNoise(float2(x * 4.3, seed * 90.0)), thread = finishNoise(float2(x * 17.0, q.y * 0.35 + seed * 31.0)), fine = finishNoise(float2(x * 52.0, q.y * 0.9));
        fine = lerp(fine, 0.5, saturate(dist / 40.0));
        float ends = exp(-e * 11.0);
        float len = size.y * saturate(0.22 + 0.62 * broad + 0.30 * ends);
        float fall = 1.0 - smoothstep(0.12 * len, len, q.y);
        cover = saturate(smoothstep(0.32, 0.68, 0.42 * broad + 0.38 * thread + 0.20 * fine) * 0.95 + ends * (0.35 + 0.5 * thread))
              * fall * smoothstep(0.0, 0.07, e) * smoothstep(0.0, 0.03, q.y) * sqrt(lies) * 0.9;
        left = float3(0.40, 0.385, 0.36);
    }
    else
    {
        const float2 c = q - size * 0.5;
        const float R = size.x * 0.5, r = length(c) / R;
        if (r > 1.0) discard;                                   // the corners of a round one
        const float2 own = c + seed * float2(131.0, 77.0);
        if (kind == 3)
        {
            // Drop upon drop: a blot in the middle, single ones thrown around it.
            float edge = r + (finishFbm(own * 6.0) - 0.5) * 0.75;
            float blot = 1.0 - smoothstep(0.18, 0.62, edge);
            float2 cell = floor(own * 9.0);
            float2 o = frac(own * 9.0) - 0.25 - 0.5 * float2(weatherHash(cell + 3.0), weatherHash(cell + 19.0));
            float drop = (1.0 - smoothstep(0.07, 0.13 + 0.12 * weatherHash(cell + 7.0), length(o))) * step(0.62, weatherHash(cell + 41.0)) * (1.0 - smoothstep(0.55, 0.95, r)) * saturate(1.4 - dist / 26.0);
            cover = saturate(blot * 0.85 + drop * 0.7) * lies;
            left = float3(0.36, 0.36, 0.375);
        }
        else if (kind == 4)
        {
            float2 cell = floor(own * 4.6);
            float h = weatherHash(cell + 3.7);
            if (h > 0.60)
            {
                float2 at = float2(weatherHash(cell + 11.0), weatherHash(cell + 29.0)) * 0.6 + 0.2;
                float rim = (0.009 + 0.012 * weatherHash(cell + 53.0)) * (0.86 + 0.28 * finishNoise(own * 90.0));
                cover = (1.0 - smoothstep(rim * 0.72, rim, length((frac(own * 4.6) - at) / 4.6))) * (1.0 - smoothstep(0.75, 1.0, r)) * lies;
            }
            left = h > 0.93 ? float3(1.18, 1.14, 1.12) : float3(0.50, 0.49, 0.48);
        }
        else if (kind == 5)
        {
            float edge = r + (finishFbm(own * 2.6 + 9.0) - 0.5) * 0.85;
            float inside = 1.0 - smoothstep(0.52, 0.56, edge), rim = inside * smoothstep(0.38, 0.53, edge);
            cover = inside * (0.30 + 0.45 * rim) * lies;
            left = float3(0.55, 0.52, 0.48);
        }
        else
        {
            // It dried from the rim inwards and stopped a few times on the way.
            float edge = r + (finishFbm(own * 0.9 + 3.0) - 0.5) * 1.1 + (finishFbm(own * 5.0) - 0.5) * 0.10;
            float inside = 1.0 - smoothstep(0.60, 0.70, edge);
            float rings = max(1.0 - smoothstep(0.0, 0.055, abs(edge - 0.62)), 0.6 * (1.0 - smoothstep(0.0, 0.045, abs(edge - 0.42))));
            // Pale dust in one, dark silt in the next.
            float3 silt = seed < 0.4 ? float3(1.24, 1.19, 1.08) : float3(0.68, 0.65, 0.60);
            left = lerp(silt, float3(0.50, 0.46, 0.40), saturate(rings));
            cover = saturate(inside * 0.75 + rings) * (1.0 - smoothstep(0.86, 1.0, r)) * lies;
        }
    }
    cover = saturate(cover * gDetailParams.w) * (1.0 - smoothstep(0.65 * reach, reach, dist));
    clip(cover - 0.004);
    return float4(lerp(float3(1, 1, 1), left, cover * i.at.w), 1.0);
}
