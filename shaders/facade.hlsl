// =============================================================================
//  facade.hlsl - the houses.
//
//  One vertex format for everything: an offset from an anchor, an anchor in
//  instance half sizes, and what it is made of. Walls are the same thing with
//  no anchors and a world position baked in (instance.building < 0, the
//  building travels in the tangent's w).
//
//  A texel of a tintable set is a NEUTRAL - 0.35 linear - and its alpha says
//  how much of the building's colour goes on it and which of the building's two
//  tones: 0 is raw (mortar, bare wood, rust), 0.3..1 runs from one to the other.
//  That is one brick texture for every colour of brick in the Village, with
//  mortar that stays mortar.
//
//  Weather comes from three places: the height above the pavement, how far
//  below the nearest ledge a pixel is (baked into the wall mesh), and the relief
//  of the surface itself. Nothing is painted into the tiles that the eye could
//  catch repeating.
// =============================================================================
#include "pbr.hlsli"
#include "passes.hlsli"

Texture2DArray gFacAC : register(t10);   // 2048: colour, tint in alpha
Texture2DArray gFacAN : register(t11);   // normal xy
Texture2DArray gFacAO : register(t12);   // r occlusion, g height, b metal, a roughness
Texture2DArray gFacBC : register(t13);   // 1024, the same three
Texture2DArray gFacBN : register(t14);
Texture2DArray gFacBO : register(t15);
Texture2D gGrunge : register(t16);       // r blotches, g runs, b fine, a splashes
Texture2D gRooms  : register(t17);       // 4 x 2 back walls
Texture2D gSigns  : register(t18);       // 2 x 8 boards, alpha = lettering
SamplerState gFacSamp  : register(s4);
SamplerState gFacClamp : register(s5);

Texture2D gFac : register(t19);          // a row to a building, ten texels of colours and codes
cbuffer CBFacFrame : register(b11)
{
    float4 gFacFrame;      // x night 0..1
};
float4 fac(uint b, int row) { return gFac.Load(int3(row, (int)b, 0)); }

#define M_WOOD    6
#define M_IRON    8
#define M_METAL   9
#define M_ROOF    10
#define M_CANVAS  11
#define M_COUNT   13
#define M_GLASS   32
#define M_SIGN    33
#define M_LAMP    34
#define M_DARK    35
#define M_WALL    48
#define M_SIDE    49
#define M_TRIM    50

#define FF_ASHLAR   1
#define FF_NOWEATHER 4
#define FF_PARALLAX 8
#define FF_CURTAIN  16
#define FF_SHOP     32
#define FF_THROUGH  64

#define NEUTRAL 0.35
static const float kMetres[M_COUNT] = { 3.25, 3.25, 3.2, 1.6, 1.6, 1.6, 1.2, 1.2, 0.8, 1.0, 3.0, 0.6, 2.0 };
static const float kRelief[3] = { 0.0150, 0.0200, 0.0080 };

// ----------------------------------------------------------------- vertex ---
struct FacIn
{
    float3 pos    : POSITION;
    float4 anchor : ANCHOR;
    float4 nrm    : NORMAL;
    float4 tan    : TANGENT;
    float2 uv     : TEXCOORD0;
    uint4  mat    : TEXCOORD1;     // material, tint slot, ao, flags
    float2 wx     : TEXCOORD2;
    float4 i0     : INSTANCE0;     // position, building
    float4 i1     : INSTANCE1;     // half size, seed
    float4 i2     : INSTANCE2;     // cos, sin, lit, misc
};

struct FacOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float4 tan  : TEXCOORD2;       // w = per-piece random
    float4 uv   : TEXCOORD3;       // xy texture, zw local x, y
    float4 wx   : TEXCOORD4;       // x metres under a ledge (< 0 none), y across it, z ao
    nointerpolation uint4  id   : TEXCOORD5;   // material, tint, building, flags
    nointerpolation float4 inst : TEXCOORD6;   // half x, half y, seed, lit
    nointerpolation float2 more : TEXCOORD7;   // misc, original material code
};

float3 facRotate(float3 p, float4 i2) { return float3(i2.x * p.x + i2.y * p.z, p.y, -i2.y * p.x + i2.x * p.z); }

float3 facLocal(FacIn v) { return v.pos + v.anchor.xyz * 4.0 * v.i1.xyz; }
float3 facWorld(FacIn v) { return v.i0.xyz + facRotate(facLocal(v), v.i2); }

uint facBuilding(FacIn v)
{
    return v.i0.w < -0.5 ? (uint)(v.tan.w * 127.0 + 0.5) : (uint)(v.i0.w + 0.5);
}
uint facMaterial(uint code, uint b)
{
    if (code == M_WALL) return (uint)(fac(b, 0).w + 0.5);
    if (code == M_SIDE) return (uint)(fac(b, 5).w + 0.5);
    if (code == M_TRIM) return (uint)(fac(b, 2).w + 0.5);
    return code;
}

FacOut VSMain(FacIn v)
{
    FacOut o;
    uint b = facBuilding(v);
    float3 local = facLocal(v);
    precise float3 wpos = facWorld(v);
    precise float4 clip = mul(float4(wpos, 1.0), gViewProj);
    o.wpos = wpos;
    o.clip = clip;
    o.nrm = normalize(facRotate(v.nrm.xyz, v.i2));
    float3 T = normalize(facRotate(v.tan.xyz, v.i2));
    o.tan = float4(T, v.anchor.w);
    uint code = v.mat.x;
    uint mat = facMaterial(code, b);

    float2 uv;
    if (code == M_GLASS)
        uv = float2(0.5 - 0.5 * local.x / v.i1.x, 0.5 - 0.5 * local.y / v.i1.y);
    else if (code == M_SIGN)
    {
        float board = floor(saturate(v.i2.w) * 15.99);
        float col = floor(board / 8.0), row = board - col * 8.0;
        uv = float2((v.uv.x * 0.984 + 0.008 + col) * 0.5, (v.uv.y * 0.94 + 0.03 + row) * 0.125);
    }
    else if (code == M_WALL || code == M_SIDE || v.i0.w < -0.5)
    {
        // In the world, so a module made of wall - a spandrel, a buttress -
        // carries the courses of the wall it is in.
        uv = float2(dot(o.wpos, T), dot(o.wpos, cross(o.nrm, T))) + fac(b, 9).xy * float2(3.25, 0.0);
    }
    else
    {
        float3 an = v.anchor.xyz * 4.0 * v.i1.xyz;
        uv = v.uv + float2(dot(an, v.tan.xyz), dot(an, cross(v.nrm.xyz, v.tan.xyz)));
        uv += frac(v.i1.w * float2(17.13, 29.71)) * 3.0;
    }
    o.uv = float4(uv, local.xy);
    o.wx = float4(v.wx.x < -0.99 ? -1.0 : v.wx.x * 32.0, v.wx.y * 4.0, v.mat.z / 255.0, 0.0);
    o.id = uint4(mat, v.mat.y, b, v.mat.w);
    o.inst = float4(v.i1.xy, v.i1.w, v.i2.z);
    o.more = float2(v.i2.w, (float)code);
    return o;
}

// ---------------------------------------------------------- depth passes ----
struct PreOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    nointerpolation float rough : TEXCOORD2;
};
PreOut VSPrepass(FacIn v)
{
    PreOut o;
    precise float3 wpos = facWorld(v);
    precise float4 clip = mul(float4(wpos, 1.0), gViewProj);
    o.wpos = wpos;
    o.clip = clip;
    o.nrm = facRotate(v.nrm.xyz, v.i2);
    o.rough = v.mat.x == M_GLASS ? 0.05 : 0.85;
    return o;
}
float4 PSPrepass(PreOut i) : SV_Target
{
    float3 N = normalize(i.nrm), ignored = 1.0;
    float rough = i.rough, metal = 0.0;
    if (i.rough > 0.1) applyWeatherSurface(ignored, rough, metal, N, i.wpos);
    return packPrepass(N, rough, metal, i.wpos);
}
float4 VSShadow(FacIn v) : SV_POSITION { return mul(float4(facWorld(v), 1.0), gShadowViewProj); }

// ---------------------------------------------------------------- sampling --
struct Tex { float3 c; float a; float2 n; float ao, h, metal, rough; };

Tex facSample(uint id, float2 uvm, float2 dx, float2 dy)
{
    Tex t;
    float k = 1.0 / kMetres[id];
    float4 c, o; float2 n;
    if (id < 3)
    {
        float3 st = float3(uvm * k, (float)id);
        c = gFacAC.SampleGrad(gFacSamp, st, dx * k, dy * k);
        n = gFacAN.SampleGrad(gFacSamp, st, dx * k, dy * k).rg;
        o = gFacAO.SampleGrad(gFacSamp, st, dx * k, dy * k);
    }
    else
    {
        float3 st = float3(uvm * k, (float)(id - 3));
        c = gFacBC.SampleGrad(gFacSamp, st, dx * k, dy * k);
        n = gFacBN.SampleGrad(gFacSamp, st, dx * k, dy * k).rg;
        o = gFacBO.SampleGrad(gFacSamp, st, dx * k, dy * k);
    }
    t.c = c.rgb; t.a = c.a; t.n = n * 2.0 - 1.0;
    t.ao = o.r; t.h = o.g; t.metal = o.b; t.rough = o.a;
    return t;
}

void facTint(uint slot, uint b, out float3 A, out float3 B)
{
    A = float3(0.7, 0.69, 0.66); B = A * 0.88;
    if (slot == 0)      { A = fac(b, 0).rgb; B = fac(b, 1).rgb; }
    else if (slot == 1) { A = fac(b, 5).rgb; B = fac(b, 6).rgb; }
    else if (slot == 2) { A = fac(b, 2).rgb; B = A * 0.86; }
    else if (slot == 3) { A = fac(b, 3).rgb; B = A * 0.92; }
    else if (slot == 4) { A = fac(b, 4).rgb; B = A * 0.90; }
    else if (slot == 5) { A = fac(b, 7).rgb; B = A * 0.90; }
    else if (slot == 6) { A = fac(b, 8).rgb; B = A * 0.90; }
    else if (slot == 8)  { A = float3(0.026, 0.026, 0.028); B = A * 0.8; }
    else if (slot == 9)  { A = float3(0.300, 0.290, 0.270); B = A * 0.8; }
    else if (slot == 10) { A = float3(0.400, 0.405, 0.400); B = A * 0.85; }
    else if (slot == 12) { A = float3(0.060, 0.058, 0.056); B = A * 0.8; }
    else if (slot == 13) { A = float3(0.215, 0.208, 0.196); B = A * 0.75; }
    else if (slot == 14) { A = float3(0.500, 0.360, 0.150); B = A * 0.8; }
    else if (slot == 15) { A = float3(0.085, 0.150, 0.045); B = A * 0.6; }
    else if (slot == 16) { A = float3(0.055, 0.038, 0.026); B = A * 0.7; }
}

float facHash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }

// ------------------------------------------------------------------ opaque --
float4 facOpaque(FacOut i, float dist)
{
    uint mat = i.id.x, b = i.id.z, flags = i.id.w, code = (uint)(i.more.y + 0.5);
    float3 N = normalize(i.nrm), T = normalize(i.tan.xyz - N * dot(N, i.tan.xyz)), B = cross(N, T);
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float2 uv = i.uv.xy;
    // Half a mip sharper than the hardware would: TAA is there to resolve it,
    // and a brick course at sixty metres is worth every bit of it.
    float2 dx = ddx(uv) * 0.72, dy = ddy(uv) * 0.72;

    // ---- relief, up close ----
    float pom = (flags & FF_PARALLAX) && mat < 3 ? saturate((9.0 - dist) / 4.0) : 0.0;
    [branch] if (pom > 0.01)
    {
        float3 vt = float3(dot(V, T), dot(V, B), dot(V, N));
        float depth = kRelief[mat] * 0.75 * pom;
        float2 shift = -vt.xy / max(vt.z, 0.28) * depth;
        const int steps = 10;
        float k = 1.0 / kMetres[mat], layer = 1.0 / steps, d = 0.0, prev = 0.0;
        float2 at = uv; float h = 1.0 - gFacAO.SampleGrad(gFacSamp, float3(at * k, mat), dx * k, dy * k).g, hp = h;
        [loop] for (int s = 0; s < steps && d < h; ++s)
        {
            prev = d; hp = h;
            d += layer;
            at = uv + shift * d;
            h = 1.0 - gFacAO.SampleGrad(gFacSamp, float3(at * k, mat), dx * k, dy * k).g;
        }
        float a = h - d, c = hp - prev;
        float w = saturate(c / max(c - a, 1e-4));
        uv += shift * lerp(prev, d, w);
    }

    Tex t = facSample(mat, uv, dx, dy);

    // ---- colour ----
    float3 A, Bt; facTint(i.id.y, b, A, Bt);
    float tone = saturate((t.a - 0.3) / 0.7), mask = smoothstep(0.03, 0.25, t.a);
    float piece = i.tan.w;
    float ashTone = 0.0, groove = 0.0; float2 ashN = 0.0;

    // Ashlar: courses tied to the world, so they meet the storeys and the next wall.
    [branch] if ((flags & FF_ASHLAR) && mat >= 2 && mat <= 5 && (code != M_WALL || fac(b, 1).w > 1.5))
    {
        float course = fac(b, 4).w * (code == M_TRIM ? 0.95 : 1.0), wide = course * 2.3;
        float y = i.wpos.y + 0.002, u = dot(i.wpos, T) + fac(b, 9).x * 5.0;
        float row = floor(y / course), off = facHash(float2(row, (float)b)) * wide;
        float bx = floor((u + off) / wide);
        float split = facHash(float2(bx, row * 3.0 + b)) ;
        float fx = frac((u + off) / wide) * wide, jx = wide * (0.30 + 0.4 * split);
        float dxj = min(min(fx, wide - fx), split > 0.45 ? abs(fx - jx) : 9.0);
        float blockId = bx * 2.0 + (split > 0.45 && fx > jx ? 1.0 : 0.0);
        float fy = frac(y / course) * course, dyj = min(fy, course - fy);
        float fw = max(fwidth(y), fwidth(u));
        float d = min(dxj, dyj);
        float hw = 0.0045;
        groove = (1.0 - smoothstep(hw - fw * 0.5, hw + 0.004 + fw, d)) * saturate((hw + 0.004) / (fw + 0.002));
        float slope = smoothstep(0.016, 0.007, d) * smoothstep(0.001, 0.005, d) * saturate(0.010 / (fw + 1e-4));
        float sx = (fx < wide - fx) ? 1.0 : -1.0;
        if (split > 0.45 && abs(fx - jx) < min(fx, wide - fx)) sx = fx > jx ? 1.0 : -1.0;
        float sy = fy < course - fy ? -1.0 : 1.0;      // B runs down
        ashN = (dxj < dyj) ? float2(-sx, 0.0) : float2(0.0, -sy);
        ashN *= slope * 0.75;
        ashTone = facHash(float2(blockId, row + b * 7.0)) - 0.5;
        tone = saturate(tone * 0.6 + 0.2 + ashTone * 0.8);
        // a little of its own lie per block
        ashN += (float2(facHash(float2(blockId, row)), facHash(float2(row, blockId))) - 0.5) * 0.03;
    }

    float painted = 0.0, bare = 1.0;
    float3 base;
    if (code == M_WALL && i.id.y == 0 && frac(fac(b, 1).w * 0.5) > 0.25)
    {
        // Painted brick: one skin of colour over brick and joint, letting go
        // where a big slow noise says so, proud bricks first.
        float n = gGrunge.Sample(gFacSamp, uv * 0.13 + fac(b, 9).xy).r;
        float f = gGrunge.Sample(gFacSamp, uv * 0.61 + fac(b, 9).yx).b;
        float thr = 0.80 - 0.10 * fac(b, 3).w + 0.10 * saturate(i.wpos.y * 0.12);
        bare = smoothstep(0.0, 0.030, n * 0.75 + f * 0.22 + (t.h - 0.5) * 0.16 - thr);
        float lum = dot(t.c, float3(0.3, 0.6, 0.1)) / NEUTRAL;
        float3 paint = A * lerp(1.0, lum, 0.30);
        float3 under = t.c * lerp(1.0, Bt / NEUTRAL, mask);
        base = lerp(paint, under, bare);
        t.rough = lerp(0.60 + 0.08 * f, t.rough, bare);
        t.n *= lerp(0.72, 1.0, bare);
        painted = 1.0 - bare;
    }
    else
    {
        if (abs(piece) > 0.001 && (mat == 3 || mat == M_IRON + 99)) tone = saturate(0.5 + 0.5 * piece);
        float3 tint = lerp(Bt, A, tone);
        if (mat == M_CANVAS && i.id.y == 5 && piece > 0.5) tint = float3(0.66, 0.62, 0.52);          // awning stripe
        if (i.id.y == 15 || i.id.y == 16) tint *= 1.0 + 0.5 * piece;
        base = t.c * lerp(1.0, tint / NEUTRAL, mask);
        if (i.id.y == 14) { t.metal = 1.0; t.rough = 0.38; }                                          // brass
    }
    base *= 1.0 + ashTone * 0.10;
    base *= 1.0 - 0.45 * groove;

    float rough = t.rough, metal = t.metal, ao = t.ao * i.wx.z * (1.0 - 0.35 * groove);

    // ---- weather, by where on the building it is ----
    float y = i.wpos.y, dirt = fac(b, 3).w;
    if (!(flags & FF_NOWEATHER))
    {
        float2 wuv = float2(dot(i.wpos, T), -i.wpos.y);
        if (abs(N.y) > 0.6) wuv = i.wpos.xz;
        float4 g1 = gGrunge.Sample(gFacSamp, wuv * 0.087 + fac(b, 9).xz);
        float4 g2 = gGrunge.Sample(gFacSamp, wuv * float2(0.37, 0.31) + fac(b, 9).zy);
        float blot = g1.r, fine = g2.b;
        float wallish = saturate(1.0 - abs(N.y) * 1.6);
        float cavity = saturate(1.0 - t.ao) * 0.6 + saturate(0.55 - t.h) * 0.7;

        // large-scale tone: no wall is one colour
        base *= 1.0 + (blot - 0.5) * 0.34 + (fine - 0.5) * 0.12;
        base *= lerp(float3(1.03, 1.0, 0.96), float3(0.97, 1.0, 1.03), saturate(g1.b * 1.4 - 0.2));

        // the pavement's splash, and a century of shoes
        float low = saturate(1.0 - y / (0.9 + 1.1 * blot)) * wallish;
        low *= low;
        base = lerp(base, base * float3(0.42, 0.40, 0.37) + float3(0.010, 0.009, 0.007), low * (0.55 + 0.45 * fine) * dirt);
        float splash = saturate(1.0 - y / 0.42) * g2.a * wallish;
        base = lerp(base, float3(0.16, 0.145, 0.12), splash * 0.35 * dirt);
        rough = lerp(rough, 0.95, low * 0.5);

        // bleached and washed where the rain and the sun get at it
        float high = saturate((y - 5.0) / 11.0) * wallish * (1.0 - bare * 0.0);
        float lum = dot(base, float3(0.30, 0.59, 0.11));
        base = lerp(base, lerp(base, lum.xxx, 0.28) * 1.14, high * (0.35 + 0.65 * blot) * 0.75);

        // streaks and soot under whatever sticks out above
        if (i.wx.x >= 0.0)
        {
            float sd = i.wx.x, sx = i.wx.y;
            float wide = step(2.5, sx);
            float ends = smoothstep(0.30, 0.80, abs(sx)) * smoothstep(1.02, 0.90, abs(sx)) + 0.35 * smoothstep(1.0, 0.8, abs(sx));
            ends = lerp(ends, 0.55, wide);
            float2 ru = float2(dot(i.wpos, T) * 0.34, y * 0.055 + fac(b, 9).x * 7.0);
            float run = gGrunge.Sample(gFacSamp, ru).g * 0.65 + gGrunge.Sample(gFacSamp, ru * float2(2.3, 1.7) + 0.37).g * 0.45;
            float reach = lerp(0.95, 1.5, wide) * (0.5 + 0.9 * blot);
            float st = run * ends * exp(-sd / reach) * wallish;
            base = lerp(base, base * float3(0.30, 0.29, 0.28), saturate(st * 1.15) * dirt);
            // a pale lime wash in the gaps between them
            base = lerp(base, base * 1.18 + 0.012, saturate((0.35 - run) * 1.6) * ends * exp(-sd / (reach * 0.7)) * 0.45 * wallish);
            // soot where the rain never reaches
            float soot = exp(-sd / lerp(0.16, 0.50, wide)) * (0.55 + 0.6 * fine);
            base *= 1.0 - saturate(soot * lerp(0.42, 0.50, wide)) * (0.5 + 0.5 * dirt) * (wallish * 0.8 + 0.2);
            ao *= 1.0 - 0.40 * exp(-sd / lerp(0.05, 0.14, wide));
            // moss and black crust on an upward ledge
        }
        float up = saturate(N.y * 1.3 - 0.2);
        base = lerp(base, base * float3(0.50, 0.49, 0.46) + 0.008, up * (0.35 + 0.55 * blot) * dirt * step(0.05, y));
        rough = lerp(rough, 0.95, up * 0.5);
        float under = saturate(-N.y);
        base *= 1.0 - 0.35 * under * dirt;
        // dirt sits in the joints
        base *= 1.0 - saturate(cavity) * 0.42 * dirt * (0.5 + 0.5 * fine) * (1.0 - painted * 0.5);
    }

    // ---- normal ----
    float2 n2 = t.n * (mat < 2 ? 1.20 : mat == 2 ? 1.1 : 1.0) + ashN;
    float nz = sqrt(saturate(1.0 - dot(n2, n2)));
    float3 Nm = normalize(n2.x * T + n2.y * B + max(nz, 0.15) * N);
    float close = saturate((5.0 - dist) / 4.0);
    [branch] if (close > 0.01 && (mat <= 5 || mat == 12))
        Nm = applyDetail(Nm, T, 1.0, uv, (float)4, 7.0, 0.32 * close, rough, ao);

    applyWeatherSurface(base, rough, metal, Nm, i.wpos);
    float3 c = shadeSurface(Nm, i.wpos, base, rough, metal, ao, i.clip.xy, 0.0);
    return float4(applyFog(c, i.wpos), 1.0);
}

// ------------------------------------------------------------------- glass --
// The street the window faces, for the half of a reflection that is not sky: a
// row of houses across the road, invented but in the right light.
float3 facStreet(float3 wpos, float3 R, float3 N, float3 T, float seed, float night)
{
    [branch] if (rtOn(RT_MIRROR))
    {
        const float4 m = rtMirror(wpos, 0.05);
        if (m.a > 0.5) return m.rgb;
    }
    float3 sky = gSpecular.SampleLevel(gIblSamp, R, 0.0).rgb * gIblParams.y;
    float rn = dot(R, N);
    if (rn < 0.015) return lerp(sky, gSky.rgb, 0.3);
    float dist = 17.0 / rn;
    float3 hp = wpos + R * dist;
    float u = dot(hp, T) + seed * 60.0;
    float lot = u / 10.5, id = floor(lot), f = frac(lot);
    float hgt = 9.5 + 7.5 * facHash(float2(id, seed * 13.0));
    float edge = 0.04 + dist * 0.004;
    float body = smoothstep(hgt + edge * 8.0, hgt - edge * 8.0, hp.y) * smoothstep(0.0, edge, f) * smoothstep(1.0, 1.0 - edge, f);
    float3 irr = gIrradiance.SampleLevel(gIblSamp, -N, 0.0).rgb * gIblParams.y;
    float3 sun = gLightColor.rgb * saturate(dot(-N, gLightDir.xyz)) * (1.0 / PM_PI);
    float r = facHash(float2(id, 3.0));
    float3 alb = r < 0.45 ? float3(0.20, 0.085, 0.06) : r < 0.75 ? float3(0.12, 0.075, 0.055) : float3(0.42, 0.37, 0.29);
    float2 cell = float2(u / 2.1, hp.y / 3.1), cf = abs(frac(cell) - 0.5);
    float soft = 0.03 + dist * 0.0022;
    float win = smoothstep(0.24 + soft, 0.24 - soft, cf.x) * smoothstep(0.30 + soft, 0.30 - soft, cf.y);
    float3 wall = alb * (irr + sun);
    float lit = step(0.62, facHash(floor(cell) + seed)) * night;
    float3 pane = sky * 0.10 + float3(1.0, 0.70, 0.40) * lit * 0.5;
    wall = lerp(wall, pane, win * 0.85);
    float3 road = float3(0.085, 0.082, 0.078) * (gIrradiance.SampleLevel(gIblSamp, float3(0, 1, 0), 0.0).rgb * gIblParams.y + gLightColor.rgb * saturate(gLightDir.y) * 0.22);
    wall = lerp(road, wall, smoothstep(-0.8, 0.6, hp.y));
    wall = lerp(wall, gSky.rgb, saturate(dist / 190.0));
    body = lerp(body, 1.0, smoothstep(0.6, -0.6, hp.y));
    return lerp(sky, wall, body);
}

float4 facGlass(FacOut i, float dist)
{
    uint b = i.id.z, flags = i.id.w;
    float night = gFacFrame.x, seed = i.inst.z, lit = i.inst.w;
    float3 N = normalize(i.nrm), T = normalize(i.tan.xyz - N * dot(N, i.tan.xyz)), B = cross(N, T);
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float2 q = i.uv.xy;                        // 0..1 across the whole opening, right and down
    float hx = i.inst.x, hy = i.inst.y;

    // Old sheet glass: every pane hangs its own way and none of them is flat.
    float wob = saturate(1.0 - dist / 45.0);
    float2 g = gGrunge.Sample(gFacSamp, i.wpos.y * float2(0.21, 0.33) + dot(i.wpos, T) * float2(0.37, 0.29) + seed).rb - 0.5;
    float2 tilt = float2(i.tan.w, frac(i.tan.w * 7.31) * 2.0 - 1.0) * 0.010 + g * 0.016 * wob;
    float3 Nw = normalize(N + T * tilt.x + B * tilt.y);
    float NoV = saturate(dot(Nw, V));
    float F = 0.065 + 0.935 * pow(1.0 - NoV, 5.0);
    float3 refl = facStreet(i.wpos, reflect(-V, Nw), N, T, frac(seed * 0.37 + b * 0.117), night);

    float ndl = saturate(dot(N, gLightDir.xyz));
    float sh = shadowFactor(i.wpos, N, ndl) * gScreenAO.Load(int3((int2)i.clip.xy, 0)).g;
    float3 irr = gIrradiance.SampleLevel(gIblSamp, N, 0.0).rgb * gIblParams.y * (0.55 + 0.45 * gScreenAO.Load(int3((int2)i.clip.xy, 0)).r);
    float3 sunIn = gLightColor.rgb * ndl * sh * (1.0 / PM_PI);

    // ---- the room ----
    float3 D = float3(dot(-V, T), dot(-V, B), dot(V, N));
    D.z = max(D.z, 0.04);
    float3 p0 = float3((q.x - 0.5) * 2.0 * hx, (q.y - 0.5) * 2.0 * hy, 0.0);
    bool shop = (flags & FF_SHOP) != 0, through = (flags & FF_THROUGH) != 0;
    float rx = shop ? hx + 0.5 : max(hx + 0.85, 1.6), top = -(hy + (shop ? 0.15 : 0.38)), bot = hy + (shop ? 0.45 : 0.78), deep = shop ? 4.6 : 3.0 + 1.6 * frac(seed * 5.7);
    float3 tt = float3(((D.x > 0 ? rx : -rx) - p0.x) / (abs(D.x) < 1e-4 ? 1e-4 : D.x),
                       ((D.y > 0 ? bot : top) - p0.y) / (abs(D.y) < 1e-4 ? 1e-4 : D.y), deep / D.z);
    float tmin = min(tt.x, min(tt.y, tt.z));
    float3 hit = p0 + D * tmin;
    float room = floor(frac(seed * 3.91 + b * 0.31) * 7.99);
    float2 tile = float2(fmod(room, 4.0), floor(room / 4.0)), cellSz = float2(0.25, 0.5);
    float v01 = saturate((hit.y - top) / (bot - top)), u01 = saturate((hit.x + rx) / (2.0 * rx));
    float3 alb; float side = 1.0;
    if (tmin == tt.z)      alb = gRooms.SampleLevel(gFacClamp, (tile + clamp(float2(u01, v01), 0.02, 0.98)) * cellSz, saturate(dist / 30.0) * 2.0).rgb;
    else if (tmin == tt.x) { alb = gRooms.SampleLevel(gFacClamp, (tile + float2(0.5, clamp(v01, 0.05, 0.90))) * cellSz, 4.0).rgb * 0.92; side = 0.8; }
    else if (D.y > 0)      { alb = float3(0.20, 0.125, 0.075) * (0.85 + 0.25 * step(0.5, frac(hit.x * 4.0))); side = 0.75; }
    else                   alb = float3(0.66, 0.64, 0.60);
    if (shop && tmin == tt.z)
    {
        // stock: shelves of boxes in the accent colours
        float2 s = float2(u01 * 9.0 + floor(v01 * 5.0) * 3.7, v01 * 5.0);
        float k = facHash(floor(s) + floor(b * 3.0));
        float3 col = lerp(float3(0.42, 0.34, 0.24), lerp(fac(b, 7).rgb * 2.2, float3(0.65, 0.60, 0.48), facHash(floor(s) + 7.0)), step(0.25, k));
        float2 sf = frac(s);
        alb = lerp(float3(0.14, 0.10, 0.07), col, step(0.10, sf.x) * step(sf.x, 0.90) * step(0.25 + 0.4 * k, sf.y) * step(sf.y, 0.92));
    }
    if (through) { alb *= 0.45; }
    float depthFall = 1.0 / (1.0 + 0.32 * hit.z * hit.z);
    float3 dayIn = (irr * 0.50 + sunIn * 0.10) * depthFall * 0.62;
    // the sun lands on the floor near the sill
    if (D.y > 0 && tmin == tt.y) dayIn += sunIn * saturate(1.0 - hit.z * 0.8) * 0.45;
    float turnOn = 0.12 + 0.55 * frac(lit * 17.3);
    float on = (lit < (shop ? 0.85 : fac(b, 8).w) ? 1.0 : 0.0) * smoothstep(turnOn, turnOn + 0.06, night);
    float hueK = frac(lit * 7.7);
    float3 lampC = hueK < 0.60 ? float3(1.0, 0.66, 0.36) : hueK < 0.88 ? float3(1.0, 0.82, 0.60) : float3(0.62, 0.78, 1.0);
    if (shop) lampC = lerp(float3(1.0, 0.84, 0.62), float3(0.92, 0.96, 1.0), step(0.6, hueK));
    float3 lp = float3((frac(seed * 9.1) - 0.5) * rx, top + 0.55, deep * 0.55);
    float ld = distance(hit, lp);
    float3 lampE = lampC * on * (shop ? 1.15 : 0.80 * (0.55 + 0.75 * frac(lit * 3.3))) / (0.35 + 0.22 * ld * ld);
    float3 inside = alb * side * (dayIn + lampE) + (on * lampC * 0.6) * exp(-ld * 6.0);

    // ---- what hangs in front of it ----
    float cover = 0.0; float3 cloth = 0.0;
    if (flags & FF_CURTAIN)
    {
        float3 pc = p0 + D * (0.11 / D.z);
        float r = frac(seed * 23.7 + b * 0.071), r2 = frac(seed * 51.3), r3 = frac(seed * 87.9);
        if (through) r = r * 0.45 + 0.50;
        float3 fabric = r3 < 0.35 ? float3(0.62, 0.57, 0.48) : r3 < 0.55 ? float3(0.40, 0.10, 0.08) : r3 < 0.72 ? float3(0.16, 0.22, 0.26) : r3 < 0.88 ? float3(0.50, 0.42, 0.26) : float3(0.55, 0.56, 0.55);
        float fold = 0.5 + 0.5 * sin(pc.x * 52.0 + 2.0 * sin(pc.x * 9.0 + seed * 30.0) + 0.8 * sin(pc.y * 2.0));
        float shade = 0.50 + 0.50 * fold, trans = 0.5;
        if (r < 0.16) {}
        else if (r < 0.46)
        {
            float wl = hx * (0.22 + 0.50 * r2), wr = hx * (0.22 + 0.50 * frac(r2 * 3.7));
            float pinch = 0.16 * hx * smoothstep(0.1, 0.5, (pc.y / hy) * 0.5 + 0.5) * step(0.5, frac(r2 * 9.1));
            cover = max(smoothstep(-hx + wl - pinch + 0.02, -hx + wl - pinch - 0.02, pc.x), smoothstep(hx - wr + pinch - 0.02, hx - wr + pinch + 0.02, pc.x));
        }
        else if (r < 0.66)
        {
            float drop = -hy + 2.0 * hy * (0.18 + 0.62 * r2);
            cover = smoothstep(drop + 0.006, drop - 0.006, pc.y);
            fabric = r3 < 0.6 ? float3(0.64, 0.60, 0.50) : float3(0.46, 0.47, 0.42);
            shade = 0.92 + 0.08 * sin(pc.x * 5.0) - 0.25 * smoothstep(drop - 0.05, drop - 0.035, pc.y) * step(pc.y, drop);
            trans = 0.75;
        }
        else if (r < 0.82)
        {
            float drop = -hy + 2.0 * hy * (0.35 + 0.65 * r2), sl = frac(pc.y / 0.045);
            float fine = saturate(1.0 - dist / 30.0);
            cover = smoothstep(drop + 0.004, drop - 0.004, pc.y) * lerp(0.80, smoothstep(0.0, 0.10, sl) * smoothstep(0.86, 0.72, sl), fine);
            fabric = float3(0.66, 0.65, 0.61); shade = lerp(0.8, 0.60 + 0.40 * sl, fine); trans = 0.35;
        }
        else { cover = 0.62 + 0.20 * fold; fabric = float3(0.66, 0.65, 0.62); trans = 0.95; }
        cloth = fabric * shade * (irr * 0.80 + sunIn * 0.75) + fabric * (0.55 + 0.45 * shade) * trans * lampC * on * 0.55;
    }
    inside = lerp(inside, cloth, cover);

    // ---- put together ----
    float3 c = inside * float3(0.83, 0.87, 0.85) * (1.0 - F) + refl * F;
    float4 gr = gGrunge.Sample(gFacSamp, float2(dot(i.wpos, T), -i.wpos.y) * 0.45 + fac(b, 9).xy);
    float rim = smoothstep(0.80, 1.0, max(abs(q.x - 0.5), abs(q.y - 0.5)) * 2.0);
    float film = saturate(0.05 + 0.16 * gr.r * gr.b + 0.10 * gr.g + 0.16 * rim * gr.b) * (0.4 + 0.6 * fac(b, 3).w) * (shop ? 0.4 : 1.0);
    c = lerp(c, float3(0.30, 0.285, 0.25) * (irr + sunIn), film);

    Surface s = makeSurface(Nw, i.wpos, float3(0, 0, 0), 0.10, 0.0, 1.0);
    c += min(directLight(s, gLightDir.xyz, gLightColor.rgb, sh), 24.0) * (1.0 - film);
    c += evalPunctualLights(s, i.wpos) * 0.6;
    c += gWet.z * 0.10;
    return float4(applyFog(c, i.wpos), 1.0);
}

float4 PSMain(FacOut i) : SV_Target
{
    float dist = distance(gCamPos.xyz, i.wpos);
    uint mat = i.id.x;
    [branch] if (mat == M_GLASS) return facGlass(i, dist);
    [branch] if (mat < M_COUNT) return facOpaque(i, dist);

    float3 N = normalize(i.nrm);
    if (mat == M_SIGN)
    {
        float4 t = gSigns.Sample(gFacSamp, i.uv.xy);
        float4 g = gGrunge.Sample(gFacSamp, i.wpos.xy * 0.3 + i.wpos.z * 0.3);
        float3 base = t.rgb * (0.82 + 0.30 * g.r);
        float rough = 0.48 + 0.2 * g.b, metal = 0.0;
        applyWeatherSurface(base, rough, metal, N, i.wpos);
        float3 c = shadeSurface(N, i.wpos, base, rough, 0.0, 1.0, i.clip.xy, 0.0);
        c += t.rgb * gFacFrame.x * (0.10 + 0.55 * t.a);
        return float4(applyFog(c, i.wpos), 1.0);
    }
    if (mat == M_LAMP)
    {
        float3 c = shadeSurface(N, i.wpos, float3(0.62, 0.58, 0.50), 0.25, 0.0, 1.0, i.clip.xy, 0.0);
        c += float3(1.0, 0.70, 0.38) * gFacFrame.x * 7.0;
        return float4(applyFog(c, i.wpos), 1.0);
    }
    float3 d = shadeSurface(N, i.wpos, float3(0.012, 0.012, 0.012), 0.9, 0.0, i.wx.z, i.clip.xy, 0.0);
    return float4(applyFog(d, i.wpos), 1.0);
}
