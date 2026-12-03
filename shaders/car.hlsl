// =============================================================================
//  car.hlsl - everything a car is made of, in one instanced shader.
//
//  The vertex says which material it is (one byte) and which lamp it belongs to
//  (another); the instance says what colour the car is, how dirty it is and
//  which lamps are on. So a car is a handful of draws however many materials it
//  wears, and twenty cars of one kind are the same handful.
//
//  Paint is three things on top of each other: a pigment coat with metal flakes
//  in it, a clear coat that mirrors the street, and whatever the street has
//  thrown on both. The clear coat is its own specular lobe, because a car is the
//  one object in a city where you see two highlights from the same lamp.
//
//  Meshes arrive in the car's own author space: y is the height above the road
//  at rest, which is what dirt, dust and spray are painted by.
// =============================================================================
#include "pbr.hlsli"

Texture2D gCarColor  : register(t16);
Texture2D gCarNormal : register(t17);
Texture2D gCarOrm    : register(t18);

// Must match tools/city_cars/geo.h.
#define M_PAINT 0
#define M_PAINT2 1
#define M_PLASTIC 2
#define M_GLOSS 3
#define M_CHROME 4
#define M_ALLOY 5
#define M_RUBBER 6
#define M_ATLAS 7
#define M_CARBON 8
#define M_DISC 9
#define M_CALIPER 10
#define M_MIRROR 11
#define M_REFLECT 12
#define M_HEADBULB 13
#define M_TAILBULB 14
#define M_INDBULB 15
#define M_REVBULB 16
#define M_UNDER 17
#define M_SOFT 18
#define M_SEAT 19
#define M_STEEL 20
#define M_PLATE 21
#define M_LINING 22
#define M_MESHGRILLE 23
#define M_TYRE 24
#define M_DECAL 25
#define M_SEAT2 26
#define M_BLACKHOLE 27
#define M_PERSON 28
#define M_GLASS 40
#define M_LENS 41
#define M_LENSRED 42
#define M_LENSAMBER 43

struct CarIn
{
    float3 pos : POSITION;
    float4 nrm : NORMAL;
    float4 tan : TANGENT;
    float2 uv  : TEXCOORD0;
    uint4  id  : BLENDINDICES;      // material, lamp, ao, extra
    float4 w0  : INSTANCE0;         // world matrix, rows of its transpose
    float4 w1  : INSTANCE1;
    float4 w2  : INSTANCE2;
    float4 paint  : INSTANCE3;      // rgb linear, w metal flake 0..1
    float4 paint2 : INSTANCE4;      // rgb, w dirt 0..1
    float4 lampA  : INSTANCE5;      // head, tail, brake, reverse
    float4 lampB  : INSTANCE6;      // indicator left, right, beacon, roof sign
    float4 rim    : INSTANCE7;      // rgb, w seed 0..1
    float4 cabin  : INSTANCE8;      // rgb, w damage 0..1
    float4 dead   : INSTANCE9;      // head L, head R, tail L, tail R: 1 = broken
    float4 coatp  : INSTANCE10;     // x coat roughness, y glass tint, w flags: 1 running, 2 painted calipers
};

struct CarOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float4 tan  : TEXCOORD2;
    float2 uv   : TEXCOORD3;
    float3 opos : TEXCOORD4;
    float3 onrm : TEXCOORD5;
    float  ao   : TEXCOORD6;
    nointerpolation uint2 id : TEXCOORD7;
    nointerpolation float4 paint  : TEXCOORD8;
    nointerpolation float4 paint2 : TEXCOORD9;
    nointerpolation float4 lampA  : TEXCOORD10;
    nointerpolation float4 lampB  : TEXCOORD11;
    nointerpolation float4 rim    : TEXCOORD12;
    nointerpolation float4 cabin  : TEXCOORD13;
    nointerpolation float4 dead   : TEXCOORD14;
    nointerpolation float4 coatp  : TEXCOORD15;
};

float3 instPos(CarIn i, float3 p) { return float3(dot(i.w0, float4(p, 1)), dot(i.w1, float4(p, 1)), dot(i.w2, float4(p, 1))); }
float3 instDir(CarIn i, float3 d) { return float3(dot(i.w0.xyz, d), dot(i.w1.xyz, d), dot(i.w2.xyz, d)); }

CarOut VSMain(CarIn i)
{
    CarOut o;
    o.wpos = instPos(i, i.pos);
    o.nrm  = normalize(instDir(i, i.nrm.xyz));
    o.tan  = float4(normalize(instDir(i, i.tan.xyz) + 1e-6), i.nrm.w < 0.0 ? -1.0 : 1.0);
    o.uv   = i.uv;
    o.opos = i.pos;
    o.onrm = i.nrm.xyz;
    o.ao   = i.id.z * (1.0 / 255.0);
    o.id   = i.id.xy;
    o.paint = i.paint; o.paint2 = i.paint2; o.lampA = i.lampA; o.lampB = i.lampB;
    o.rim = i.rim; o.cabin = i.cabin; o.dead = i.dead; o.coatp = i.coatp;
    o.clip = mul(float4(o.wpos, 1.0), gViewProj);
    return o;
}

// ------------------------------------------------------------ depth passes --
struct DepthOut { float4 clip : SV_POSITION; };
DepthOut VSShadow(CarIn i)
{
    DepthOut o;
    o.clip = mul(float4(instPos(i, i.pos), 1.0), gShadowViewProj);
    return o;
}
void PSShadow(DepthOut i) {}

struct PreOut
{
    float4 clip : SV_POSITION;
    float3 nrm  : TEXCOORD0;
    float  depth: TEXCOORD1;
    float3 wpos : TEXCOORD2;
    nointerpolation float2 rm : TEXCOORD3;
};

// What screen space reflections should see. Everything else says "rough", which
// costs nothing and reflects nothing.
float2 roughMetalOf(uint m, float4 coatp)
{
    if (m == M_PAINT || m == M_PAINT2) return float2(max(coatp.x, 0.06), 0.0);
    if (m == M_GLOSS)  return float2(0.10, 0.0);
    if (m == M_CHROME || m == M_MIRROR) return float2(0.08, 1.0);
    if (m == M_ALLOY)  return float2(0.34, 1.0);
    if (m == M_DISC || m == M_STEEL) return float2(0.42, 1.0);
    if (m == M_CARBON) return float2(0.12, 0.0);
    return float2(0.8, 0.0);
}

PreOut VSPrepass(CarIn i)
{
    PreOut o;
    o.wpos  = instPos(i, i.pos);
    o.nrm   = normalize(instDir(i, i.nrm.xyz));
    o.depth = dot(o.wpos - gCamPos.xyz, gCamFwd.xyz);
    o.rm    = roughMetalOf(i.id.x, i.coatp);
    o.clip  = mul(float4(o.wpos, 1.0), gViewProj);
    return o;
}

float2 octEncodeC(float3 n)
{
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;
}

float4 PSPrepass(PreOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    float rough = i.rm.x, metal = i.rm.y;
    // Snow has to kill the mirror here as well as in the shading pass.
    if (gWet.y > 0.001) { float3 c = 1.0; applyWeatherSurface(c, rough, metal, N, i.wpos); }
    return float4(octEncodeC(N), packRoughMetal(rough, metal), i.depth);
}

// ------------------------------------------------------------------ noise ---
float h31(float3 p) { p = frac(p * 0.1031); p += dot(p, p.zyx + 31.32); return frac((p.x + p.y) * p.z); }
float3 h33(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return frac((p.xxy + p.yxx) * p.zyx); }
float vnoise(float3 p)
{
    float3 i = floor(p), f = frac(p); f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(lerp(h31(i), h31(i + float3(1,0,0)), f.x), lerp(h31(i + float3(0,1,0)), h31(i + float3(1,1,0)), f.x), f.y),
                lerp(lerp(h31(i + float3(0,0,1)), h31(i + float3(1,0,1)), f.x), lerp(h31(i + float3(0,1,1)), h31(i + float3(1,1,1)), f.x), f.y), f.z);
}
float3 noiseGrad(float3 p)
{
    const float e = 0.35;
    float c = vnoise(p);
    return float3(vnoise(p + float3(e,0,0)) - c, vnoise(p + float3(0,e,0)) - c, vnoise(p + float3(0,0,e)) - c) / e;
}

// The 2D plane a point is best looked at in, for drops and fine dirt.
float2 planeOf(float3 p, float3 n)
{
    float3 a = abs(n);
    if (a.y > a.x && a.y > a.z) return p.xz;
    return a.x > a.z ? p.zy : p.xy;
}

// Beads on a waxed panel: a jittered cell each, a spherical cap in it. Returns
// the slope of the water surface and how much of the pixel is under a drop.
float3 rainBeads(float3 p, float3 n, float amount, float t)
{
    float3 outv = 0.0;
    [unroll] for (int k = 0; k < 2; ++k)
    {
        float s = k == 0 ? 95.0 : 210.0;
        float2 q = planeOf(p, n) * s;
        // on a flank the big ones run
        if (k == 0 && abs(n.y) < 0.5) q.y += t * (2.0 + 5.0 * frac(sin(floor(q.x) * 12.9898) * 43758.5));
        float2 c = floor(q);
        float h = h31(float3(c, 3.0 + k));
        if (h > amount) continue;
        float2 o = float2(h31(float3(c, 7.0)), h31(float3(c, 11.0))) * 0.5 + 0.25;
        float2 d = frac(q) - o;
        float r = 0.14 + 0.16 * h31(float3(c, 17.0));
        float l = length(d);
        if (l < r) { outv.xy = d / r; outv.z = 1.0; }
    }
    return outv;
}

// ---------------------------------------------------------------- shading ---
struct Coat { float3 N; float k; float rough; };

float coatSpec(Coat c, float3 V, float3 L)
{
    float NoL = saturate(dot(c.N, L));
    if (NoL <= 0.0) return 0.0;
    float3 H = normalize(V + L);
    float a = c.rough * c.rough;
    float NoV = abs(dot(c.N, V)) + 1e-5;
    return D_GGX(saturate(dot(c.N, H)), a) * V_SmithGGXCorrelated(NoV, NoL, a)
         * F_Schlick1(saturate(dot(L, H)), 0.04, 1.0) * NoL * c.k;
}

// shadeSurface() from pbr.hlsli with a clear coat over it, and every light
// evaluated once for both.
float3 shadeCar(float3 N, float3 wpos, float3 base, float rough, float metal, float ao, float refl,
                Coat coat, float2 pixel, float specOcc)
{
    float2 screen = gScreenAO.Load(int3((int2)pixel, 0)).rg;
    ao *= screen.r;
    Surface s = makeSurface(N, wpos, base, rough, metal, ao);
    s.reflectance = refl;

    float ndl = saturate(dot(s.N, gLightDir.xyz));
    float sh  = shadowFactor(wpos, s.N, ndl) * screen.g;

    float NoVc = abs(dot(coat.N, s.V)) + 1e-5;
    float Fc = coat.k * F_Schlick1(NoVc, 0.04, 1.0);
    float under = 1.0 - Fc;

    float3 c = (directLight(s, gLightDir.xyz, gLightColor.rgb, sh) + evalIBL(s)) * under;
    if (coat.k > 0.0)
    {
        c += coatSpec(coat, s.V, gLightDir.xyz) * gLightColor.rgb * sh;
        float3 R = reflect(-s.V, coat.N);
        float lod = coat.rough * max(gIblParams.x - 1.0, 0.0);
        c += gSpecular.SampleLevel(gIblSamp, R, lod).rgb * Fc * specOcc
           * specularAO(NoVc, s.ao, coat.rough) * gIblParams.y;
    }

    int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    for (int i = 0; i < n; ++i)
    {
        float3 toL = gLights[i].posRange.xyz - wpos;
        float d2 = dot(toL, toL), range = gLights[i].posRange.w;
        if (d2 >= range * range) continue;
        float3 L = toL / sqrt(max(d2, 1e-8));
        float atten = distanceAttenuation(d2, range);
        if (gLights[i].cone.y > 0.5)
        {
            float cd = dot(-L, gLights[i].dirInner.xyz), outer = gLights[i].cone.x;
            float t = saturate((cd - outer) / max(gLights[i].dirInner.w - outer, 1e-4));
            atten *= t * t;
        }
        if (atten <= 1e-5) continue;
        float shadow = 1.0;
        int slot = (int)gLights[i].cone.z;
        if (slot >= 0) shadow = spotShadowFactor(slot, wpos, s.N);
        int pslot = (int)gLights[i].cone.w;
        if (pslot >= 0) shadow = pointShadowFactor(pslot, wpos, s.N, gLights[i].posRange.xyz);
        if (shadow <= 0.0) continue;
        float3 E = gLights[i].color.rgb * gLights[i].color.w * atten;
        c += directLight(s, L, E, shadow) * under;
        if (coat.k > 0.0) c += min(coatSpec(coat, s.V, L), 40.0) * E * shadow;
    }
    c += diffuseColorOf(s) * gWet.z * float3(0.55, 0.60, 0.75) * (0.45 + 0.55 * saturate(s.N.y * 0.5 + 0.5));
    return applyWaterLight(c, wpos, s.N, ndl * sh);
}

// Which lamp of the instance this vertex belongs to, as the light it gives.
float3 lampOf(CarOut i, uint lamp)
{
    uint f = lamp & 15u;
    if (f == 0u) return 0.0;
    bool left = (lamp & 32u) != 0u, rear = (lamp & 128u) != 0u;
    float ind = left ? i.lampB.x : i.lampB.y;
    if (f == 1u) return float3(1.00, 0.95, 0.86) * i.lampA.x * 42.0 * (1.0 - (left ? i.dead.x : i.dead.y));
    if (f == 2u) return float3(0.95, 0.97, 1.00) * max(i.lampA.x * 9.0, 2.2 * (float)(((uint)(i.coatp.w + 0.5)) & 1u)) * (1.0 - (left ? i.dead.x : i.dead.y));
    if (f == 3u) return float3(1.00, 0.045, 0.02) * i.lampA.y * 5.0 * (1.0 - (left ? i.dead.z : i.dead.w));
    if (f == 4u) return float3(1.00, 0.045, 0.02) * i.lampA.z * 16.0 * (1.0 - (left ? i.dead.z : i.dead.w));
    if (f == 7u) return float3(1.00, 0.045, 0.02) * max(i.lampA.y * 4.0, i.lampA.z * 15.0) * (1.0 - (left ? i.dead.z : i.dead.w));
    if (f == 5u)
    {
        float dead = rear ? (left ? i.dead.z : i.dead.w) : (left ? i.dead.x : i.dead.y);
        return float3(1.00, 0.36, 0.03) * ind * 16.0 * (1.0 - dead);
    }
    if (f == 6u) return float3(0.95, 0.97, 1.00) * i.lampA.w * 10.0;
    if (f == 8u) return float3(1.00, 0.80, 0.38) * i.lampB.w * 3.2;
    if (f == 9u) return (left ? float3(1.00, 0.03, 0.03) : float3(0.05, 0.16, 1.00)) * 34.0
                       * i.lampB.z * step(0.5, frac(gCamPos.w * 2.3 + (left ? 0.0 : 0.5)));
    if (f == 10u) return float3(1.0, 0.95, 0.85) * max(i.lampA.y, 0.0) * 1.4;
    return 0.0;
}

float4 PSMain(CarOut i) : SV_Target
{
    uint  m = i.id.x;
    float3 N = normalize(i.nrm);
    float3 Ng = N;
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float dist = distance(gCamPos.xyz, i.wpos);
    float3 base = 0.5;
    float rough = 0.6, metal = 0.0, refl = 0.5, ao = i.ao;
    Coat coat; coat.N = N; coat.k = 0.0; coat.rough = 0.08;
    float3 emit = 0.0;
    float dirt = i.paint2.w;
    float dirtTake = 1.0;                   // how well this material holds it
    float px = length(fwidth(i.opos));      // metres a pixel covers

    float3 op = i.opos;
    bool atlas = false;

    if (m == M_PAINT || m == M_PAINT2)
    {
        base = m == M_PAINT ? i.paint.rgb : i.paint2.rgb;
        float flake = i.paint.w * (m == M_PAINT ? 1.0 : 0.35);
        // flakes: each cell is a tiny mirror lying nearly flat in the lacquer
        float cells = 1400.0;
        float vis = saturate(1.6 - px * cells * 0.9);
        float3 fn = 0.0;
        if (vis > 0.0 && flake > 0.01) fn = (h33(floor(op * cells)) - 0.5) * vis;
        N = normalize(N + fn * 0.34 * flake);
        float NoV = saturate(dot(Ng, V));
        base *= lerp(1.0, lerp(0.62, 1.08, NoV), flake);       // the flop: darker at the edge
        metal = 0.62 * flake;
        rough = lerp(0.52, 0.40, flake);
        coat.k = 1.0;
        coat.rough = i.coatp.x;
        // orange peel: a few millimetres, and only close enough to see it
        float op1 = saturate(1.0 - px * 160.0);
        if (op1 > 0.0) coat.N = normalize(Ng + noiseGrad(op * 170.0) * 0.0065 * op1);
        dirtTake = 0.8;
    }
    else if (m == M_PLASTIC) { base = 0.020; rough = 0.66; refl = 0.42; float g = saturate(1.0 - px * 500.0); if (g > 0.0) N = normalize(N + noiseGrad(op * 620.0) * 0.07 * g); }
    else if (m == M_GLOSS)   { base = 0.006; rough = 0.35; coat.k = 1.0; coat.rough = 0.055; dirtTake = 0.6; }
    else if (m == M_CHROME)  { base = float3(0.60, 0.61, 0.63); rough = 0.085; metal = 1.0; dirtTake = 0.5; }
    else if (m == M_ALLOY)   { base = i.rim.rgb; rough = 0.34; metal = 0.85; coat.k = 0.6; coat.rough = 0.16; }
    else if (m == M_RUBBER)  { base = 0.013; rough = 0.78; refl = 0.35; }
    else if (m == M_CARBON)
    {
        float2 q = planeOf(op, i.onrm) * 240.0;
        float tw = step(0.5, frac((floor(q.x) + floor(q.y)) * 0.25));
        base = lerp(0.010, 0.032, tw); rough = lerp(0.35, 0.5, tw); coat.k = 1.0; coat.rough = 0.06;
    }
    else if (m == M_DISC)    { base = float3(0.40, 0.39, 0.38); rough = 0.36; metal = 1.0; float r = length(op.yz); rough += 0.10 * sin(r * 2600.0) * saturate(1.0 - px * 900.0); }
    else if (m == M_CALIPER) { base = (((uint)(i.coatp.w + 0.5)) & 2u) ? float3(0.45, 0.02, 0.015) : float3(0.10, 0.10, 0.105); rough = 0.38; coat.k = 0.5; coat.rough = 0.15; }
    else if (m == M_MIRROR)  { base = float3(0.55, 0.57, 0.60); rough = 0.045; metal = 1.0; dirtTake = 0.3; }
    else if (m == M_REFLECT) { base = float3(0.50, 0.51, 0.53); rough = 0.16; metal = 1.0; dirtTake = 0.0; }
    else if (m == M_HEADBULB){ base = float3(0.55, 0.57, 0.60); rough = 0.06; coat.k = 1.0; coat.rough = 0.05; dirtTake = 0.0; }
    else if (m == M_TAILBULB){ base = float3(0.24, 0.008, 0.005); rough = 0.22; coat.k = 1.0; coat.rough = 0.08; dirtTake = 0.0; }
    else if (m == M_INDBULB) { base = float3(0.42, 0.15, 0.012); rough = 0.22; coat.k = 0.8; dirtTake = 0.0; }
    else if (m == M_REVBULB) { base = float3(0.50, 0.50, 0.50); rough = 0.18; coat.k = 0.8; dirtTake = 0.0; }
    else if (m == M_UNDER)   { base = 0.014; rough = 0.9; refl = 0.3; }
    else if (m == M_SOFT)    { base = float3(0.017, 0.017, 0.018); rough = 0.72; refl = 0.40; dirtTake = 0.0; float g = saturate(1.0 - px * 420.0); if (g > 0.0) N = normalize(N + noiseGrad(op * 480.0) * 0.12 * g); }
    else if (m == M_LINING)  { base = float3(0.20, 0.195, 0.185); rough = 0.95; refl = 0.2; dirtTake = 0.0; }
    else if (m == M_STEEL)   { base = float3(0.30, 0.295, 0.29); rough = 0.36; metal = 1.0; }
    else if (m == M_BLACKHOLE) { base = 0.004; rough = 0.95; refl = 0.2; dirtTake = 0.0; }
    else atlas = true;

    if (atlas)
    {
        float2 uv = i.uv;
        if (m == M_PLATE)      // sixteen plates painted side by side, 4 x 4
        {
            uint pn = (uint)(i.rim.w * 15.99);
            uv += float2((pn & 3u) * 0.0625, (pn >> 2) * 0.03125);
        }
        float lod = min(gCarColor.CalculateLevelOfDetail(gDetailSamp, uv), 4.5);
        float3 c = gCarColor.SampleLevel(gDetailSamp, uv, lod).rgb;
        float3 orm = gCarOrm.SampleLevel(gDetailSamp, uv, lod).rgb;
        base = c; ao *= orm.r; rough = orm.g; metal = orm.b;
        if (m == M_SEAT)  base = c * i.cabin.rgb * 2.0;
        if (m == M_SEAT2) base = c * lerp(i.cabin.rgb, float3(0.02, 0.02, 0.02), 0.75) * 2.0;
        if (m == M_PERSON) { float3 k = float3(frac(i.rim.w * 7.31), frac(i.rim.w * 3.77), frac(i.rim.w * 13.1)); base = c.g > 0.5 && c.r < 0.3 ? lerp(float3(0.05,0.06,0.09), float3(0.30,0.28,0.26), k) : c; }
        if (m == M_TYRE || m == M_SEAT || m == M_SEAT2 || m == M_PERSON) refl = 0.38;
        if (m == M_PLATE) { coat.k = 0.35; coat.rough = 0.25; }
        float2 nxy = gCarNormal.SampleLevel(gDetailSamp, uv, lod).rg * 2.0 - 1.0;
        float3 T = normalize(i.tan.xyz - N * dot(N, i.tan.xyz));
        float3 B = cross(N, T) * i.tan.w;
        N = normalize(nxy.x * T + nxy.y * B + sqrt(saturate(1.0 - dot(nxy, nxy))) * N);
        coat.N = N;
        if (m == M_SEAT || m == M_SEAT2 || m == M_PERSON) dirtTake = 0.0;
    }

    // ---- what the street has put on it -------------------------------------
    if (dirtTake > 0.0 && dirt > 0.001)
    {
        float y = op.y;
        if (m == M_TYRE || m == M_ALLOY || m == M_DISC || m == M_CALIPER) y = 0.22;
        float n1 = vnoise(op * 9.0 + i.rim.w * 37.0), n2 = vnoise(op * 41.0);
        float low = saturate(1.0 - (y - 0.16) / 0.50);
        float film = dirt * (low * low * (0.55 + 0.75 * n1) + 0.10 * n1 * saturate(i.onrm.y));
        film += dirt * low * saturate(n2 - 0.58) * 1.4;
        film += dirt * saturate(0.75 - i.ao) * 0.35;                         // seams hold it
        film = saturate(film) * dirtTake * 0.85;
        film *= 1.0 - 0.55 * saturate(gAtmos.z);                             // rain washes it
        float3 dust = lerp(float3(0.135, 0.118, 0.095), float3(0.06, 0.053, 0.045), saturate(gWet.x));
        base = lerp(base, dust, film);
        rough = lerp(rough, 0.85, film);
        metal *= 1.0 - film;
        coat.k *= 1.0 - film * 0.9;
        coat.rough = lerp(coat.rough, 0.45, saturate(film * 1.6));
    }

    // a wrecked car has lost its shine where the paint has gone
    if (coat.k > 0.0 && (m == M_PAINT || m == M_PAINT2) && i.cabin.w > 0.02)
    {
        float sc = saturate((vnoise(op * float3(26, 90, 7)) - (1.02 - 0.42 * i.cabin.w)) * 7.0);
        base = lerp(base, float3(0.16, 0.155, 0.15), sc); coat.k *= 1.0 - sc; rough = lerp(rough, 0.6, sc);
    }
    // bare metal where a panel has folded: the CPU writes how far it moved
    // into the extra byte's place in the uv of paint vertices
    if ((m == M_PAINT || m == M_PAINT2) && i.uv.x > 0.001)
    {
        float bare = saturate(i.uv.x * (0.55 + 0.9 * vnoise(op * 33.0)) - 0.18);
        base = lerp(base, float3(0.30, 0.30, 0.31) * (0.7 + 0.5 * vnoise(op * 120.0)), bare * 0.8);
        coat.k *= 1.0 - bare; rough = lerp(rough, 0.48, bare); metal = lerp(metal, 0.5, bare);
    }

    // ---- weather -------------------------------------------------------------
    float wet = saturate(gWet.x);
    if (wet > 0.01 && coat.k > 0.05 && dist < 14.0)
    {
        float3 bd = rainBeads(op, i.onrm, wet * 0.55 * saturate(0.4 + abs(Ng.y)), gCamPos.w * saturate(gAtmos.z));
        float fade = saturate(1.0 - (dist - 8.0) / 6.0) * saturate(1.0 - px * 120.0);
        if (bd.z > 0.0 && fade > 0.0)
        {
            float3 t1 = normalize(cross(Ng, abs(Ng.y) > 0.8 ? float3(0, 0, 1) : float3(0, 1, 0)));
            float3 t2 = cross(Ng, t1);
            coat.N = normalize(Ng + (t1 * bd.x + t2 * bd.y) * 0.55 * fade);
            coat.rough = 0.05;
        }
        base *= 1.0 - 0.12 * wet;
    }
    else if (coat.k <= 0.05 && m != M_REFLECT && m != M_HEADBULB && m != M_TAILBULB && m != M_INDBULB && m != M_SEAT && m != M_SEAT2 && m != M_SOFT && m != M_LINING && m != M_PERSON)
    {
        float y0 = gWet.y;
        applyWeatherSurface(base, rough, metal, N, i.wpos);
    }
    if (coat.k > 0.05 && gWet.y > 0.001)
    {
        float3 b0 = 0.0; float r0 = 0.5, m0 = 0.0; float3 n0 = Ng;
        applyWeatherSurface(b0, r0, m0, n0, i.wpos);
        float snow = saturate(max(b0.r, b0.g) * 1.15);
        base = lerp(base, float3(0.88, 0.90, 0.94), snow); coat.k *= 1.0 - snow; rough = lerp(rough, 0.85, snow); metal *= 1.0 - snow;
        N = normalize(lerp(N, n0, snow));
    }

    emit = lampOf(i, i.id.y);
    float3 c = shadeCar(N, i.wpos, base, rough, metal, ao, refl, coat, i.clip.xy, lerp(0.35, 1.0, ao));

    // a lamp is brightest where you look into it
    if (any(emit > 0.0)) c += emit * (0.35 + 0.65 * saturate(dot(Ng, V))) * (m == M_REFLECT ? 0.06 : 1.0);

    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}

// ------------------------------------------------------------------ glass ---
// Premultiplied: rgb is what the pane adds, alpha is what it takes away.
float4 PSGlass(CarOut i, bool front : SV_IsFrontFace) : SV_Target
{
    uint  m = i.id.x;
    float3 N = normalize(i.nrm);
    float3 V = normalize(gCamPos.xyz - i.wpos);
    if (dot(N, V) < 0.0) N = -N;
    float NoV = abs(dot(N, V)) + 1e-5;
    float dist = distance(gCamPos.xyz, i.wpos);

    Coat coat; coat.N = N; coat.k = 1.0; coat.rough = 0.045;
    float3 body = 0.0; float a = 0.0; float3 emit = 0.0;
    float edge = i.uv.x;                                  // metres in from the edge of the pane

    if (m == M_GLASS)
    {
        float through = lerp(0.80, 0.16, saturate(i.coatp.y * (i.uv.y > 0.5 ? 1.0 : 0.35)));
        through = pow(through, 1.0 / max(NoV, 0.35));
        a = 1.0 - through;
        body = float3(0.004, 0.006, 0.006) * a;
        // the black band baked into the edge of the pane, dots where it ends
        float band = 0.028;
        float dots = 1.0;
        float px = length(fwidth(i.opos));
        float2 q = planeOf(i.opos, i.onrm) * 190.0; q.x += 0.5 * frac(floor(q.y) * 0.5) * 2.0;
        float dd = length(frac(q) - 0.5);
        float rr = 0.62 * saturate((band + 0.022 - edge) / 0.022);
        dots = smoothstep(rr, rr - 0.12 - px * 190.0, dd);
        float frit = edge < band ? 1.0 : saturate(dots) * step(edge, band + 0.022);
        body = lerp(body, 0.010, frit); a = lerp(a, 1.0, frit);
        // dust, and where the wipers have been
        float film = i.paint2.w * (0.10 + 0.16 * vnoise(i.opos * 23.0)) * saturate(0.5 + 0.8 * (1.0 - edge * 2.0));
        body += float3(0.12, 0.11, 0.09) * film * 0.35; a = saturate(a + film * 0.45);
    }
    else if (m == M_LENSRED)
    {
        float3 L0 = float3(0.34, 0.006, 0.006);
        body = L0 * 0.30; a = 0.62;
        emit = float3(1.0, 0.035, 0.02) * (i.lampA.y * 0.55 + i.lampA.z * 2.4) * (1.0 - ((i.id.y & 32u) ? i.dead.z : i.dead.w));
        // prism ribs in the moulding
        float px = length(fwidth(i.opos));
        float rib = sin(dot(i.opos, float3(0.0, 1.0, 0.0)) * 620.0) * saturate(1.0 - px * 300.0);
        coat.N = normalize(N + float3(0, 1, 0) * rib * 0.05);
    }
    else if (m == M_LENSAMBER) { body = float3(0.36, 0.11, 0.006) * 0.4; a = 0.6; float ind = (i.id.y & 32u) ? i.lampB.x : i.lampB.y; emit = float3(1.0, 0.34, 0.03) * ind * 5.0; }
    else if (m == M_LENS) { a = 0.07; body = 0.0; }
    else { a = 1.0; body = 0.01; coat.rough = 0.06; }     // anything opaque that is part of a pane

    float wet = saturate(gWet.x);
    if (wet > 0.01 && dist < 12.0)
    {
        float3 bd = rainBeads(i.opos, i.onrm, wet * 0.5, gCamPos.w * saturate(gAtmos.z));
        float fade = saturate(1.0 - (dist - 6.0) / 6.0);
        if (bd.z > 0.0 && fade > 0.0)
        {
            float3 t1 = normalize(cross(N, abs(N.y) > 0.8 ? float3(0, 0, 1) : float3(0, 1, 0)));
            coat.N = normalize(N + (t1 * bd.x + cross(N, t1) * bd.y) * 0.5 * fade);
            a = saturate(a + 0.10 * fade);
        }
    }
    if (gWet.y > 0.001)
    {
        float3 b0 = 0.0; float r0 = 0.5, m0 = 0.0; float3 n0 = N;
        applyWeatherSurface(b0, r0, m0, n0, i.wpos);
        float snow = saturate(b0.g * 1.1) * 0.9;
        body = lerp(body, float3(0.75, 0.78, 0.82) * 0.35, snow); a = lerp(a, 1.0, snow); coat.k *= 1.0 - snow;
    }

    // the diffuse part of whatever is opaque in the pane takes the plain light
    float ndl = saturate(dot(N, gLightDir.xyz));
    float sh = shadowFactor(i.wpos, N, ndl);
    float3 irr = gIrradiance.SampleLevel(gIblSamp, N, 0).rgb * gIblParams.y;
    float3 c = body * (irr + gLightColor.rgb * ndl * sh * (1.0 / PM_PI));

    float F = F_Schlick1(NoV, 0.045, 1.0) * coat.k;
    float3 R = reflect(-V, coat.N);
    c += gSpecular.SampleLevel(gIblSamp, R, coat.rough * max(gIblParams.x - 1.0, 0.0)).rgb * F * gIblParams.y;
    c += min(coatSpec(coat, V, gLightDir.xyz), 60.0) * gLightColor.rgb * sh;
    int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    for (int k = 0; k < n; ++k)
    {
        float3 toL = gLights[k].posRange.xyz - i.wpos;
        float d2 = dot(toL, toL), range = gLights[k].posRange.w;
        if (d2 >= range * range) continue;
        float3 L = toL / sqrt(max(d2, 1e-8));
        float atten = distanceAttenuation(d2, range);
        if (gLights[k].cone.y > 0.5)
        {
            float cd = dot(-L, gLights[k].dirInner.xyz), outer = gLights[k].cone.x;
            float t = saturate((cd - outer) / max(gLights[k].dirInner.w - outer, 1e-4));
            atten *= t * t;
        }
        c += min(coatSpec(coat, V, L), 30.0) * gLights[k].color.rgb * gLights[k].color.w * atten;
    }
    a = saturate(a + F * 0.9);
    c += emit * (0.4 + 0.6 * NoV);
    // fog over a premultiplied layer: its own light is fogged, what is behind already is
    float3 fogged = applyFog(c, i.wpos);
    float3 fogOnly = applyFog(0.0, i.wpos);
    c = c + (fogged - c) - fogOnly * (1.0 - a);
    return float4(max(c, 0.0), a);
}
