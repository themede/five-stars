// =============================================================================
//  props.hlsl - street furniture and landmarks, and the fountain's water.
//
//  One painted atlas with a unique unwrap, plus a close-up tile: the atlas holds
//  about three hundred texels a metre, which is right from three metres away and
//  mush from one. The tile is not a second painting, only grain - fibre, sand,
//  orange peel - picked per vertex, and it fades into its own mean by mip.
//
//  Per vertex, because a shared rectangle of atlas cannot know it:
//    c0.r occlusion   c0.g emissive   c0.b tint mask   c0.a detail tile
//    c1.rgb colour * 0.5              c1.a open sky above (1) or shelter (0)
// =============================================================================
#include "pbr.hlsli"
#include "passes.hlsli"

Texture2D      pAlbedo : register(t20);
Texture2D      pNormal : register(t21);
Texture2D      pOrm    : register(t22);
Texture2DArray pDetail : register(t23);
SamplerState   pSamp   : register(s5);

#define DETAIL_TILES 4.0     // a tile is a quarter of a metre
#define D_WOOD  2
#define D_STONE 3
#define D_GRANITE 4
#define D_CLOTH 8

struct VSIn
{
    float3 pos : POSITION;
    float4 nrm : NORMAL;
    float4 tan : TANGENT;
    float2 uv  : TEXCOORD0;
    float2 duv : TEXCOORD1;
    float4 c0  : COLOR0;
    float4 c1  : COLOR1;
    float4 r0  : INSTANCE0;
    float4 r1  : INSTANCE1;
    float4 r2  : INSTANCE2;
    float4 p0  : INSTANCE3;
    float4 p1  : INSTANCE4;
    float4 p2  : INSTANCE5;
    float4 tint : INSTANCE6;   // rgb, w emissive
    float4 misc : INSTANCE7;   // x seed, y time, z night
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 prev : TEXCOORD1;
    float3 nrm  : TEXCOORD2;
    float4 tan  : TEXCOORD3;
    float4 uv   : TEXCOORD4;           // xy atlas, zw metres
    float4 c0   : TEXCOORD5;
    float4 c1   : TEXCOORD6;
    nointerpolation float4 tint : TEXCOORD7;
    nointerpolation float2 misc : TEXCOORD8;   // x seed, y detail tile
    float3 lpos : TEXCOORD9;
};

float3 place(float4 a, float4 b, float4 c, float3 p)
{
    float4 q = float4(p, 1.0);
    return float3(dot(a, q), dot(b, q), dot(c, q));
}
float3 turn(VSIn i, float3 v) { return float3(dot(i.r0.xyz, v), dot(i.r1.xyz, v), dot(i.r2.xyz, v)); }

// The flag: hoisted at u = 0, so the wave grows along it.
float3 clothWave(VSIn i, float t)
{
    float w = length(gWind.xz);
    float a = saturate(i.duv.x * 0.5) * (0.03 + 0.05 * saturate(w * 0.15));
    float f = 2.2 + 0.5 * w;
    return i.nrm.xyz * (sin(i.duv.x * 4.2 - t * f) + 0.5 * sin(i.duv.x * 9.0 + i.duv.y * 2.0 - t * f * 1.7)) * a;
}

VSOut common(VSIn i)
{
    VSOut o;
    float3 p = i.pos, q = i.pos;
    float slice = floor(i.c0.a * 255.0 + 0.5);
    if (slice == D_CLOTH)
    {
        // Both faces of the cloth move the same way, whichever way they look.
        float s = i.nrm.z < 0.0 ? -1.0 : 1.0;
        p += clothWave(i, gCamPos.w) * s;
        q += clothWave(i, gCamPos.w - 0.016) * s;
    }
    o.wpos = place(i.r0, i.r1, i.r2, p);
    o.prev = place(i.p0, i.p1, i.p2, q);
    o.nrm  = normalize(turn(i, i.nrm.xyz));
    float3 t = turn(i, i.tan.xyz);
    o.tan  = float4(t / max(length(t), 1e-6), i.tan.w < 0.0 ? -1.0 : 1.0);
    o.uv   = float4(i.uv, i.duv);
    o.c0   = i.c0;
    o.c1   = i.c1;
    o.tint = i.tint;
    o.misc = float2(i.misc.x, slice);
    o.lpos = i.pos;
    o.clip = mul(float4(o.wpos, 1.0), gViewProj);
    return o;
}

VSOut VSMain(VSIn i)    { return common(i); }
VSOut VSPrepass(VSIn i) { return common(i); }

struct ShadowOut { float4 clip : SV_POSITION; float2 uv : TEXCOORD0; };
ShadowOut VSShadow(VSIn i)
{
    ShadowOut o;
    float3 p = i.pos;
    if (floor(i.c0.a * 255.0 + 0.5) == D_CLOTH) p += clothWave(i, gCamPos.w) * (i.nrm.z < 0.0 ? -1.0 : 1.0);
    o.clip = mul(float4(place(i.r0, i.r1, i.r2, p), 1.0), gShadowViewProj);
    o.uv = i.uv;
    return o;
}

// A wire two texels wide fades out of its own mips; let the threshold follow.
void cutOut(float2 uv)
{
    float lod = pAlbedo.CalculateLevelOfDetail(pSamp, uv);
    clip(pAlbedo.Sample(pSamp, uv).a - lerp(0.5, 0.18, saturate(lod * 0.45)));
}
void PSShadowCut(ShadowOut i) { clip(pAlbedo.SampleLevel(pSamp, i.uv, 1.0).a - 0.35); }

// What the surface is at this point, before the weather gets to it.
struct Texels { float3 base; float3 N; float rough, metal, ao, emis; };

Texels surface(VSOut i)
{
    Texels t;
    float3 N = normalize(i.nrm);
    float4 a = pAlbedo.Sample(pSamp, i.uv.xy);
    float3 orm = pOrm.Sample(pSamp, i.uv.xy).rgb;
    float2 nxy = pNormal.Sample(pSamp, i.uv.xy).rg * 2.0 - 1.0;
    float slice = i.misc.y;

    float3 base = a.rgb * i.c1.rgb * 2.0;
    float rough = orm.g, metal = orm.b;

    float near = 1.0;
    if (slice > 0.5)
    {
        float4 d = pDetail.Sample(gDetailSamp, float3(i.uv.zw * DETAIL_TILES, slice));
        nxy += (d.rg * 2.0 - 1.0) * 0.85;
        base *= 1.0 + (d.b - 0.5) * 1.15;
        rough = saturate(rough + (d.a - 0.5) * 0.45 * (1.0 - metal * 0.5));

        // The same tile seen from much further: breaks up the repeat of a block
        // or a plank that thirty others share.
        float g = pDetail.Sample(gDetailSamp, float3(i.lpos.xz * 0.21 + i.lpos.y * float2(0.13, 0.17) + i.misc.x * 7.0, 5)).b
                + pDetail.Sample(gDetailSamp, float3(i.lpos.zy * 0.083 + i.misc.x * 3.0, 3)).b - 1.0;
        base *= 1.0 + g * 0.9;

        // Stone under an open sky is washed pale; under a ledge it keeps a crust.
        if (slice == D_STONE || slice == D_GRANITE)
        {
            float up = saturate(N.y);
            float crust = smoothstep(0.62, 0.02, i.c1.a + g * 1.6) * (1.0 - up * 0.7);
            base = lerp(base, float3(0.052, 0.048, 0.043) + base * 0.22, crust * 0.62);
            rough = lerp(rough, 0.92, crust);
            float wash = smoothstep(0.75, 1.0, i.c1.a + g * 0.8) * saturate(0.35 + up);
            base *= 1.0 + 0.07 * wash;
        }
    }

    // Two of the same model are never quite the same colour.
    float s = frac(i.misc.x * 17.13);
    base *= 1.0 + (s - 0.5) * 0.10;
    base = lerp(base, base * i.tint.rgb, i.c0.b);

    float3 T = normalize(i.tan.xyz - N * dot(N, i.tan.xyz));
    float3 B = cross(N, T) * i.tan.w;
    float nz = sqrt(saturate(1.0 - dot(nxy, nxy)));
    t.N = normalize(nxy.x * T + nxy.y * B + max(nz, 0.15) * N);
    t.base = saturate(base);
    t.rough = clamp(rough, 0.05, 1.0);
    t.metal = metal;
    t.ao = orm.r * i.c0.r;
    t.emis = i.c0.g;
    return t;
}

PrepassOut prepass(VSOut i)
{
    float3 N = normalize(i.nrm);
    float3 orm = pOrm.Sample(pSamp, i.uv.xy).rgb;
    float rough = orm.g, metal = orm.b;
    float3 ignored = 1.0;
    applyWeatherSurface(ignored, rough, metal, N, i.wpos);
    return packPrepass(N, rough, metal, i.wpos, i.prev);
}
PrepassOut PSPrepass(VSOut i)    { return prepass(i); }
PrepassOut PSPrepassCut(VSOut i) { cutOut(i.uv.xy); return prepass(i); }

float4 shade(VSOut i, bool leaf)
{
    Texels t = surface(i);
    if (leaf) t.N = normalize(t.N + float3(0.0, 0.35, 0.0));
    applyWeatherSurface(t.base, t.rough, t.metal, t.N, i.wpos);
    float3 c = shadeSurface(t.N, i.wpos, t.base, t.rough, t.metal, t.ao, i.clip.xy, 0.0);
    // A leaf against the sun.
    if (leaf && t.metal < 0.5)
        c += t.base * gLightColor.rgb * saturate(dot(-t.N, gLightDir.xyz)) * 0.10;

    // The glass of a lamp. Brighter where the bulb is close behind it.
    if (t.emis > 0.01 && i.tint.w > 0.001)
    {
        float3 V = normalize(gCamPos.xyz - i.wpos);
        float facing = saturate(dot(normalize(i.nrm), V));
        c += t.base * i.tint.rgb * (i.tint.w * t.emis) * lerp(0.45, 1.0, facing * facing);
    }
    c = applyFog(c, i.wpos);
    return float4(c, packReflect(t.rough, t.metal));
}
float4 PSMain(VSOut i) : SV_Target    { return shade(i, false); }
float4 PSMainCut(VSOut i) : SV_Target { cutOut(i.uv.xy); return shade(i, i.misc.y < 0.5 && pOrm.Sample(pSamp, i.uv.xy).b < 0.3); }

// =============================================================================
//  The fountain. b9 is ours while these draw.
// =============================================================================
cbuffer CBFountain : register(b9)
{
    row_major float4x4 fWorld;
    float4 fParams;    // x time, y flow 0..1, z water level, w basin radius
    float4 fBowls;     // x upper bowl radius, y its rim, z lower bowl radius, w its rim
};

struct WaterIn { float3 pos : POSITION; float3 nrm : NORMAL; float2 uv : TEXCOORD0; float2 kind : TEXCOORD1; };
struct WaterOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float2 uv   : TEXCOORD2;
    float2 kind : TEXCOORD3;
    float3 lpos : TEXCOORD4;
};

float hash21(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float vnoise(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(hash21(i), hash21(i + float2(1, 0)), f.x),
                lerp(hash21(i + float2(0, 1)), hash21(i + float2(1, 1)), f.x), f.y);
}

// Height of the pool. Rings run out from where the water comes down: the curtain
// off the lower bowl and the twelve jets that fall on it.
float poolHeight(float2 p, float t)
{
    float r = length(p);
    float h = 0.0;
    float curtain = r - fBowls.z;
    h += sin(curtain * 34.0 - t * 9.0) * exp(-abs(curtain) * 3.2) * 0.9;
    h += sin(curtain * 21.0 + t * 6.0) * exp(-abs(curtain) * 2.0) * 0.5;
    h += (vnoise(p * 5.0 + float2(t * 0.6, -t * 0.4)) - 0.5) * 1.5;
    h += (vnoise(p * 11.0 - float2(t * 0.9, t * 0.7)) - 0.5) * 0.9;
    h += (vnoise(p * 24.0 + float2(-t * 1.4, t * 1.1)) - 0.5) * 0.45;
    h += sin(p.x * 3.1 + t * 1.3) * 0.22 + sin(p.y * 2.7 - t * 1.1) * 0.22;
    return h * 0.011 * fParams.y;
}

WaterOut VSPool(WaterIn i)
{
    WaterOut o;
    float3 p = i.pos;
    p.y += poolHeight(p.xz, fParams.x) * 0.8;
    float3 w = mul(float4(p, 1.0), fWorld).xyz;
    o.wpos = w; o.lpos = p; o.nrm = float3(0, 1, 0); o.uv = i.uv; o.kind = i.kind;
    o.clip = mul(float4(w, 1.0), gViewProj);
    return o;
}

float3 poolNormal(float2 p, float t)
{
    const float e = 0.012;
    float hx = poolHeight(p + float2(e, 0), t) - poolHeight(p - float2(e, 0), t);
    float hz = poolHeight(p + float2(0, e), t) - poolHeight(p - float2(0, e), t);
    return normalize(float3(-hx / (2.0 * e), 1.0, -hz / (2.0 * e)));
}

PrepassOut PSPoolPrepass(WaterOut i)
{
    float3 N = normalize(lerp(float3(0, 1, 0), poolNormal(i.lpos.xz, fParams.x), 0.6));
    return packPrepass(N, 0.06, 0.0, i.wpos, i.wpos);
}

// The floor, two hand spans down, seen through the moving surface: a mosaic of
// wedges like the one the generator paints, refracted and eaten by the water.
float3 poolFloor(float2 p, float depth, float t, out float lit)
{
    float r = length(p);
    float a = atan2(p.y, p.x);
    float rr = r / 0.21;
    float k = floor(rr);
    float n = max(8.0, floor(6.2831853 * (k + 0.5) * 0.21 / 0.24));
    float aa = (a / 6.2831853 + 0.5) * n + fmod(k, 2.0) * 0.5;
    float q = floor(aa);
    float d = min(min(frac(rr), 1.0 - frac(rr)) * 0.21, min(frac(aa), 1.0 - frac(aa)) * 6.2831853 * r / n);
    float s = hash21(float2(k, q));
    float3 c = lerp(float3(0.085, 0.125, 0.125), float3(0.19, 0.205, 0.165), s);
    if (fmod(k, 5.0) == 2.0) c = lerp(float3(0.04, 0.075, 0.10), float3(0.07, 0.115, 0.13), s);
    c *= lerp(0.45, 1.0, smoothstep(0.002, 0.008, d));
    // coins
    float2 cell = floor(p * 5.0), f = frac(p * 5.0) - 0.5;
    if (hash21(cell) < 0.10)
    {
        float2 o = (float2(hash21(cell + 3.1), hash21(cell + 7.7)) - 0.5) * 0.6;
        float cd = length(f - o);
        c = lerp(c, hash21(cell + 1.7) < 0.5 ? float3(0.28, 0.12, 0.05) : float3(0.34, 0.34, 0.32), smoothstep(0.075, 0.062, cd));
    }
    c *= 0.75 + 0.5 * vnoise(p * 2.6);
    lit = waterCaustics(p * 1.6, t * 1.4);
    return c;
}

float4 PSPool(WaterOut i) : SV_Target
{
    float t = fParams.x;
    float2 p = i.lpos.xz;
    float r = length(p);
    float3 N = poolNormal(p, t);
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float NoV = saturate(dot(N, V));

    // Refraction into a floor 0.38 m under the surface.
    float3 R = refract(-V, N, 1.0 / 1.333);
    float depth = 0.36;
    float2 q = p + R.xz / max(-R.y, 0.2) * depth;
    float caustic;
    float3 fl = poolFloor(q, depth, t, caustic);
    float path = depth / max(-R.y, 0.2);
    float3 trans = exp(-float3(1.15, 0.42, 0.30) * path);

    float sh = shadowFactor(i.wpos, float3(0, 1, 0), saturate(gLightDir.y));
    float3 sun = gLightColor.rgb * sh * saturate(gLightDir.y);
    float3 sky = gIrradiance.SampleLevel(gIblSamp, float3(0, 1, 0), 0).rgb * gIblParams.y;
    float3 c = fl * trans * (sun * (0.318 + 0.55 * caustic) + sky);
    c += float3(0.012, 0.030, 0.030) * (sky + sun * 0.3) * (1.0 - trans.g);

    // Reflection, sharp. Grazing water is a mirror; looking down it is a window.
    Surface s = makeSurface(N, i.wpos, float3(0.02, 0.02, 0.02), 0.06, 0.0, 1.0);
    float F = 0.02 + 0.98 * pow(1.0 - NoV, 5.0);
    float3 Rr = reflect(-V, N); Rr.y = abs(Rr.y);
    float3 refl = gSpecular.SampleLevel(gIblSamp, Rr, 1.0).rgb * gIblParams.y;
    c = c * (1.0 - F) + refl * F;
    c += directLight(s, gLightDir.xyz, gLightColor.rgb, sh);
    c += evalPunctualLights(s, i.wpos);

    // Foam where the curtain lands, a thin line of it along the wall.
    float land = exp(-pow((r - fBowls.z) * 4.5, 2.0));
    float foam = saturate(land * (vnoise(p * 16.0 + t * float2(0.8, -0.6)) + vnoise(p * 37.0 - t * 1.6) - 0.82) * 2.4);
    float wall = smoothstep(fParams.w - 0.10, fParams.w, r);
    foam = max(foam, wall * smoothstep(0.55, 0.8, vnoise(float2(atan2(p.y, p.x) * 14.0, t * 0.25)) + 0.1) * 0.5);
    foam *= fParams.y;
    float3 white = float3(0.72, 0.75, 0.76) * (sun * 0.318 + sky);
    c = lerp(c, white, saturate(foam) * 0.85);

    c = applyFog(c, i.wpos);
    return float4(c, packReflect(lerp(0.06, 0.8, saturate(foam * 2.0)), 0.0));
}

// ---- falling water: jets, curtains, drops. Blended, no depth write. ----------
// kind.x: 0 jet tube, 1 curtain, 2 spray quad.  uv.y runs along the fall.
WaterOut VSFall(WaterIn i)
{
    WaterOut o;
    float3 p = i.pos;
    float t = fParams.x;
    if (i.kind.x < 0.5)
        p += i.nrm * 0.006 * sin(i.uv.y * 40.0 - t * 22.0 + i.kind.y * 9.0) * i.uv.y;
    else if (i.kind.x < 1.5)
        p += i.nrm * 0.012 * (vnoise(float2(i.uv.x * 60.0, i.uv.y * 4.0 - t * 5.0)) - 0.5) * i.uv.y;
    float3 w = mul(float4(p, 1.0), fWorld).xyz;
    o.wpos = w; o.lpos = p;
    o.nrm = normalize(mul(float4(i.nrm, 0.0), fWorld).xyz);
    o.uv = i.uv; o.kind = i.kind;
    o.clip = mul(float4(w, 1.0), gViewProj);
    return o;
}

// Light through a thread of water: the sky from all round, the sun from behind.
float3 waterLight(float3 wpos, float3 N, float3 V, float sh)
{
    float3 sky = gIrradiance.SampleLevel(gIblSamp, float3(0, 1, 0), 0).rgb * gIblParams.y;
    float back = pow(saturate(dot(-V, gLightDir.xyz)), 6.0);
    float3 H = normalize(V + gLightDir.xyz);
    float spec = pow(saturate(dot(N, H)), 90.0);
    float3 c = sky * 0.85 + gLightColor.rgb * sh * (0.10 + back * 1.2 + spec * 2.2);
    for (int k = 0; k < min((int)gLightCount.x, PM_MAX_LIGHTS); ++k)
    {
        float3 toL = gLights[k].posRange.xyz - wpos;
        float d2 = dot(toL, toL), rg = gLights[k].posRange.w;
        if (d2 < rg * rg) c += gLights[k].color.rgb * gLights[k].color.w * distanceAttenuation(d2, rg) * 0.05;
    }
    return c;
}

float4 PSFall(WaterOut i) : SV_Target
{
    float t = fParams.x;
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float3 N = normalize(i.nrm);
    if (dot(N, V) < 0.0) N = -N;
    float sh = shadowFactor(i.wpos, float3(0, 1, 0), 1.0);
    float a;
    if (i.kind.x < 0.5)
    {
        // A jet breaks up as it flies.
        float n = vnoise(float2(i.uv.x * 6.0 + i.kind.y * 13.0, i.uv.y * 9.0 - t * 7.0));
        float m = vnoise(float2(i.uv.x * 11.0 + i.kind.y * 5.0, i.uv.y * 34.0 - t * 15.0));
        float broken = lerp(1.0, smoothstep(0.30, 0.75, n * 0.6 + m * 0.5), saturate(i.uv.y * 1.4));
        float rim = 1.0 - abs(dot(N, V));
        a = broken * lerp(0.55, 0.30, i.uv.y) * (0.55 + 0.45 * rim);
        N = normalize(N + float3(n - 0.5, m - 0.5, n - m) * 0.9);
    }
    else if (i.kind.x < 1.5)
    {
        // A curtain: strings of water, thin at the lip, torn at the bottom.
        float u = i.uv.x * 150.0;
        float st = vnoise(float2(u, i.uv.y * 1.3 - t * 2.6)) * 0.62 + vnoise(float2(u * 3.1, i.uv.y * 4.0 - t * 5.5)) * 0.38;
        float gap = lerp(0.20, 0.52, i.uv.y);
        a = smoothstep(gap, gap + 0.22, st) * lerp(0.60, 0.46, i.uv.y);
        N = normalize(N + float3(st - 0.5, 0.0, 0.5 - st) * 1.6);
    }
    else
    {
        float2 q = i.uv * 2.0 - 1.0;
        a = saturate(1.0 - dot(q, q));
        a *= a * 0.5;
    }
    a *= fParams.y;
    float3 c = waterLight(i.wpos, N, V, sh);
    float F = 0.04 + 0.96 * pow(1.0 - saturate(dot(N, V)), 5.0);
    c = c * 0.55 + gSpecular.SampleLevel(gIblSamp, reflect(-V, N), 2.5).rgb * gIblParams.y * (0.25 + F);
    c = applyFog(c, i.wpos);
    return float4(c, saturate(a));
}

// Drops: no vertex buffer, every drop is born from its own number and the clock.
WaterOut VSDrops(uint vid : SV_VertexID, uint iid : SV_InstanceID)
{
    WaterOut o;
    float t = fParams.x;
    float id = (float)iid;
    float h0 = hash21(float2(id, 1.3)), h1 = hash21(float2(id, 2.7)), h2 = hash21(float2(id, 5.1)), h3 = hash21(float2(id, 8.9));
    float3 p0, v; float life;
    if (iid < 220)          // off the top plume
    {
        float a = h0 * 6.2831853;
        p0 = float3(0, 2.46, 0); v = float3(cos(a) * (0.15 + 0.35 * h1), 3.4 + 1.5 * h2, sin(a) * (0.15 + 0.35 * h1)); life = 1.25;
    }
    else if (iid < 520)     // where the lower curtain lands
    {
        float a = h0 * 6.2831853, r = fBowls.z + (h1 - 0.5) * 0.12;
        p0 = float3(cos(a) * r, fParams.z, sin(a) * r); v = float3(cos(a) * (h2 - 0.4) * 0.9, 0.7 + 1.1 * h3, sin(a) * (h2 - 0.4) * 0.9); life = 0.40;
    }
    else                    // where the twelve jets come down
    {
        float a = (floor(h0 * 12.0) + 0.5) / 12.0 * 6.2831853, r = 0.95 + (h1 - 0.5) * 0.22;
        p0 = float3(cos(a) * r, 1.74, sin(a) * r) + float3(h2 - 0.5, 0, h3 - 0.5) * 0.10; v = float3((h2 - 0.5) * 1.1, 0.6 + 0.8 * h1, (h3 - 0.5) * 1.1); life = 0.32;
    }
    float age = frac(t / life + h3 * 7.0) * life;
    float3 p = p0 + v * age + float3(0, -4.9 * age * age, 0);
    float3 vel = v + float3(0, -9.8 * age, 0);
    float3 w = mul(float4(p, 1.0), fWorld).xyz;
    float2 c = float2((vid == 1 || vid == 2 || vid == 4) ? 1.0 : -1.0, (vid == 2 || vid == 4 || vid == 5) ? 1.0 : -1.0);
    float size = (0.006 + 0.010 * h1) * (iid < 220 ? 1.15 : 0.85);
    float3 view = normalize(gCamPos.xyz - w);
    float3 along = normalize(vel + float3(0, 1e-3, 0));
    float3 side = normalize(cross(along, view));
    float stretch = 1.0 + length(vel) * 0.35;
    w += side * c.x * size + along * c.y * size * stretch;
    if (p.y < fParams.z - 0.02 || fParams.y < 0.05) w = float3(0, -1000, 0);
    o.wpos = w; o.lpos = p; o.nrm = view; o.uv = c * 0.5 + 0.5; o.kind = float2(2.0, h0);
    o.clip = mul(float4(w, 1.0), gViewProj);
    return o;
}
