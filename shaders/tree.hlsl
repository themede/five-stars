// =============================================================================
//  tree.hlsl - bark, leaves, blades and impostors.
//
//  One vertex shader moves every vertex, so the prepass, the scene and the
//  shadow maps agree about where a leaf is to the bit. A leaf is cut out with
//  MSAA coverage, so the cut is antialiased, and both camera passes ask the same
//  function for it, so they cannot disagree.
//
//  Lighting of a leaf is three things a wall does not have: a bent normal that
//  makes a crown of cards shade like one volume, light that comes through the
//  blade when the sun is behind it, and a sky visibility baked through the
//  crown's own leaf density.
// =============================================================================
#include "pbr.hlsli"

cbuffer CBTree : register(b11)
{
    float4 gTree;        // x MSAA samples, y frame dither phase, zw where lying leaves begin and end to fade
    float4 gTreeSun;     // unused, reserved
    float4 gFall[18];    // six kinds of tree by three: the colours of its autumn (TreeKinds.h);
                         // w of the first is how bright its green leaf is
};

Texture2DArray gBarkC : register(t10);
Texture2DArray gBarkN : register(t11);
Texture2DArray gBarkD : register(t12);    // roughness, occlusion, height
Texture2DArray gLeafC : register(t13);    // colour, coverage
Texture2DArray gLeafN : register(t14);
Texture2DArray gLeafD : register(t15);    // roughness, transmission, occlusion; then a leaf's number (twigs) or a tint mask (the rest)
Texture2DArray gImpC  : register(t16);
Texture2DArray gImpN  : register(t17);
Texture2DArray gImpD  : register(t18);    // roughness, transmission, occlusion, leaf mask
SamplerState gTreeWrap  : register(s4);
SamplerState gTreeClamp : register(s5);

#define SLICE_IVY     6
#define SLICE_FLOWERS 7
#define SLICE_GRASS   8
#define SLICE_LITTER  9
#define SLICE_OAK     10
#define SLICE_PEAR    11
#define SLICE_BED     12

// The twigs of the big trees. Every leaf on them has a number of its own (0: it is wood),
// so a crown turns and thins leaf by leaf, not card by card.
bool isTwig(int s) { return s < 4 || s == SLICE_OAK || s == SLICE_PEAR; }
bool isLying(int s) { return s == SLICE_LITTER || s == SLICE_BED; }

struct VSIn
{
    float3 pos : POSITION;
    float4 nrm : NORMAL;       // w = baked occlusion
    float4 tan : TANGENT;      // w = handedness
    float2 uv  : TEXCOORD0;
    float4 a   : TEXCOORD1;    // x slice, y branch sway, z phase, w flutter
    float4 b   : TEXCOORD2;    // x random, y hue, z static, w depth in the crown (0 inside)
    float4 i0  : TEXCOORD4;    // base, height scale
    float4 i1  : TEXCOORD5;    // sin yaw, cos yaw, width scale, height in metres
    float4 i2  : TEXCOORD6;    // bend x, bend z (radians), wind 0..1, seed
    float4 i3  : TEXCOORD7;    // tint (a tree: x its kind + how far it has turned), fade (>0 keep below, <0 keep above)
    float4 i4  : TEXCOORD8;    // leaf colour, the share of the leaves that has fallen
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float4 nrm  : TEXCOORD1;   // w = occlusion
    float4 tan  : TEXCOORD2;
    float3 uv   : TEXCOORD3;   // z = slice
    float4 var  : TEXCOORD4;   // x random, y hue, z height above the foot, w crown depth
    nointerpolation float4 tint : TEXCOORD5;   // rgb, w = fade
    nointerpolation float4 leaf : TEXCOORD6;   // rgb, w = seed
    nointerpolation float  bare : TEXCOORD7;
};

float3 yawRot(float3 p, float2 sc) { return float3(p.x * sc.y + p.z * sc.x, p.y, -p.x * sc.x + p.z * sc.y); }

// The trunk is a rod that bends: every height turns a little further than the
// one below it, about the foot, so nothing stretches and the top goes furthest.
float3 leanBy(float3 p, float2 dir, float ang)
{
    float s = sin(ang), c = cos(ang);
    float along = dot(p.xz, dir);
    float2 rest = p.xz - dir * along;
    float  na = along * c + p.y * s;
    return float3(rest.x + dir.x * na, p.y * c - along * s, rest.y + dir.y * na);
}

void placeVertex(VSIn v, out float3 wpos, out float3 nrm, out float3 tan)
{
    float H = max(v.i1.w, 0.05);
    float3 p = v.pos * float3(v.i1.z, v.i0.w, v.i1.z);
    p   = yawRot(p, v.i1.xy);
    nrm = yawRot(v.nrm.xyz, v.i1.xy);
    tan = yawRot(v.tan.xyz, v.i1.xy);

    bool fixedPart = v.b.z > 0.5;
    if (!fixedPart)
    {
        float  t   = gCamPos.w;
        float  wsp = length(gWind.xz);
        float2 wd  = wsp > 0.2 ? gWind.xz / wsp : float2(0.6, 0.8);
        float  act = max(v.i2.z, 0.40 * saturate(wsp / 13.0)) + 0.045;

        // ---- limbs: each one a slow, separate swing -------------------------
        float ph = (v.a.z + v.i2.w) * 6.2832;
        float f  = 1.15 + v.a.z * 1.3 + 1.2 / (1.0 + H);
        float amp = act * v.a.y * (0.020 * H + 0.045);
        float s1 = sin(t * f * 1.9 + ph), s2 = sin(t * f * 1.37 + ph * 1.7 + 1.3), s3 = sin(t * f * 0.83 + ph * 0.6);
        float gust = 0.55 + 0.45 * sin(dot(v.i0.xz, wd) * 0.22 - t * 1.4);
        p.xz += (wd * (0.55 * s3 + 0.35 * gust) + float2(-wd.y, wd.x) * s1 * 0.8) * amp;
        p.y  += s2 * amp * 0.55;

        // ---- blades: quick, small, every one its own ------------------------
        float rn = v.b.x * 6.2832;
        float q  = t * (6.0 + 5.0 * v.b.x) + rn * 5.0;
        float fl = v.a.w * v.a.w * act * min(0.075, 0.09 * H) * (0.5 + 0.5 * gust);
        p += nrm * (sin(q) * fl) + tan * (sin(q * 1.31 + 2.0) * fl * 0.6);
        nrm = normalize(nrm + tan * (sin(q) * v.a.w * act * 0.35));

        // ---- the whole plant, from its own oscillator -----------------------
        float b = length(v.i2.xy);
        if (b > 1e-4)
        {
            float2 dir = v.i2.xy / b;
            float k = saturate(p.y / H);
            float ang = b * k;
            p   = leanBy(p, dir, ang);
            nrm = leanBy(nrm, dir, ang);
            tan = leanBy(tan, dir, ang);
        }
    }
    wpos = p + v.i0.xyz;
}

VSOut VSMain(VSIn v)
{
    VSOut o;
    float3 wp, n, t;
    placeVertex(v, wp, n, t);
    o.wpos = wp;
    o.nrm  = float4(n, v.nrm.w);
    o.tan  = float4(t, v.tan.w < 0.0 ? -1.0 : 1.0);
    o.uv   = float3(v.uv, v.a.x * 255.0 + 0.1);
    o.var  = float4(v.b.x, v.b.y, v.pos.y * v.i0.w, v.b.w);
    o.tint = float4(v.i3.rgb, v.i3.w);
    int slice = (int)(v.a.x * 255.0 + 0.1);
    if (isLying(slice))
    {
        // A leaf that has come down brings its colour; one of the tree's own mesh takes the kind's.
        int k = clamp((int)v.i3.x, 0, 5) * 3;
        o.tint.rgb = dot(v.a.yzw, 1.0) > 0.0 ? v.a.yzw * v.a.yzw : lerp(gFall[k + 1].rgb, gFall[k + 2].rgb, v.b.y);
        if (gTree.w > 0.0 && v.b.w < 0.5) o.tint.w = saturate((gTree.w - distance(gCamPos.xz, wp.xz)) / max(gTree.w - gTree.z, 0.1));
    }
    o.leaf = float4(v.i4.rgb, v.i2.w);
    o.bare = v.i4.w;
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

// Autumn takes the leaves one by one (leafGone), and now and then a whole twig: that one is
// folded into the foot of the tree. A share of the twigs stays up all winter, bare.
#define TWIGS_LOST 0.6
bool fallen(VSIn v)
{
    int s = (int)(v.a.x * 255.0 + 0.1);
    if (v.b.z > 0.5)                                // what lies under a tree: little of it before autumn
        return s == SLICE_LITTER && dot(v.a.yzw, 1.0) <= 0.0 && v.b.x > 0.15 + 3.0 * frac(v.i3.x) + v.i4.w;
    if (v.i4.w <= 0.004) return false;
    return isTwig(s) ? v.b.x < TWIGS_LOST * v.i4.w * v.i4.w : s < SLICE_IVY && v.b.x <= v.i4.w;
}

// A leaf's number, from the nearest texel: between two leaves there is no third. Never from
// a small mip, where all of them are the same grey.
float leafNumber(float3 uv)
{
    float w, h, n, mips;
    gLeafD.GetDimensions(0, w, h, n, mips);
    int lod = (int)min(gLeafD.CalculateLevelOfDetail(gTreeWrap, uv.xy) + 0.5, 3.0);
    float2 size = float2(w, h) / (float)(1u << (uint)lod);
    return gLeafD.Load(int4((int2)(frac(uv.xy) * size), (int)uv.z, lod)).a;
}

// Twig by twig and leaf by leaf together they lose exactly the share `bare`.
bool leafGone(float id, float card, float bare)
{
    if (bare <= 0.004 || id < 0.03) return false;
    return frac(id * 7.31 + card) < 1.0 - (1.0 - bare) / (1.0 - TWIGS_LOST * bare * bare);
}

// From green through its kind's three colours. Leaves of the outside go first, and no two
// neighbours at once. `turn` is 0 in summer and 1 when the last one is paper.
float3 leafPaint(float3 green, float kindTurn, float id, float card, float crown, out float turned)
{
    int   k = clamp((int)kindTurn, 0, 5) * 3;
    float turn = frac(kindTurn);
    turned = 0.0;
    if (turn < 0.002) return green;
    float p = 3.0 * turn + smoothstep(0.0, 0.2, turn) * ((id - 0.5) * 1.5 + (card - 0.5) * 1.9 + (crown - 0.7) * 1.1);
    float3 q = lerp(lerp(gFall[k].rgb, gFall[k + 1].rgb, saturate(p - 1.0)), gFall[k + 2].rgb, saturate(p - 2.0));
    turned = saturate(p);
    return lerp(green, q * clamp(dot(green, float3(0.30, 0.59, 0.11)) / gFall[k].w, 0.35, 1.8), turned);
}

VSOut VSLeaf(VSIn v)
{
    VSOut o = VSMain(v);
    if (fallen(v)) { o.wpos = v.i0.xyz; o.clip = mul(float4(v.i0.xyz, 1.0), gViewProj); }
    return o;
}

struct ShadowOut
{
    float4 clip : SV_POSITION;
    float3 uv   : TEXCOORD0;
    nointerpolation float2 gone : TEXCOORD1;     // the card's number, the share that is down
};

ShadowOut VSShadow(VSIn v)
{
    ShadowOut o;
    float3 wp, n, t;
    placeVertex(v, wp, n, t);
    o.uv   = float3(v.uv, v.a.x * 255.0 + 0.1);
    o.clip = mul(float4(wp, 1.0), gShadowViewProj);
    o.gone = float2(v.b.x, v.i4.w);
    return o;
}

ShadowOut VSShadowLeaf(VSIn v)
{
    ShadowOut o = VSShadow(v);
    if (fallen(v)) o.clip = mul(float4(v.i0.xyz, 1.0), gShadowViewProj);
    return o;
}

void PSShadowLeaf(ShadowOut i)
{
    clip(gLeafC.Sample(gTreeWrap, i.uv).a - 0.45);
    if (i.gone.y > 0.004 && isTwig((int)i.uv.z) && leafGone(leafNumber(i.uv), i.gone.x, i.gone.y)) discard;
}

// ------------------------------------------------------------- the cut-out ---
float ditherNoise(float2 px)
{
    return frac(52.9829189 * frac(dot(px + gTree.y * 5.588238, float2(0.06711056, 0.00583715))));
}

void fadeClip(float fade, float2 px)
{
    float n = ditherNoise(px);
    if (fade >= 0.0) { if (fade < 1.0) clip(fade - n - 1e-3); }
    else clip(n + fade);               // -f: keep where the noise is above f
}

// Alpha turned into how many of the pixel's samples the leaf covers.
uint coverageMask(float a)
{
    int n = (int)(gTree.x + 0.5);
    if (n <= 1) return a >= 0.5 ? 0xFFFFFFFFu : 0u;
    int k = (int)(saturate(a) * n + 0.5);
    if (n == 2) return k == 0 ? 0u : k == 1 ? 1u : 3u;
    if (n == 4) { static const uint m4[5] = { 0u, 2u, 10u, 11u, 15u }; return m4[clamp(k, 0, 4)]; }
    return k >= n ? 0xFFu : (1u << k) - 1u;
}

float leafAlpha(VSOut i)
{
    float a = gLeafC.Sample(gTreeWrap, i.uv).a;
    int s = (int)i.uv.z;
    // A bank runs out leaf by leaf: towards its rim (var.y) fewer of them are left, each whole.
    if (s == SLICE_BED) return i.var.y > 0.02 && leafNumber(i.uv) < i.var.y * 1.08 ? 0.0 : 1.0;
    // Sharpened to about a pixel: the gradient is what the coverage mask spends.
    a = (a - 0.5) / max(fwidth(a), 1e-3) + 0.5;
    // A card seen along its own edge is a streak. Twigs fade out instead; blades,
    // petals and what lies on the ground are the shape they are.
    if (isTwig(s) && leafGone(leafNumber(i.uv), i.var.x, i.bare)) return 0.0;
    if (isTwig(s) || (s < SLICE_FLOWERS && s != SLICE_IVY))
    {
        float3 Ng = normalize(cross(ddx(i.wpos), ddy(i.wpos)));
        float  e = abs(dot(Ng, normalize(gCamPos.xyz - i.wpos)));
        a *= smoothstep(0.06, 0.24, e);
    }
    return a;
}

float viewDepthOf(float3 p) { return dot(p - gCamPos.xyz, gCamFwd.xyz); }

float2 octEnc(float3 n)
{
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;
}

float4 PSPreLeaf(VSOut i, out uint cov : SV_Coverage) : SV_Target
{
    fadeClip(i.tint.w, i.clip.xy);
    cov = coverageMask(leafAlpha(i));
    if (cov == 0u) discard;

    float3 V  = normalize(gCamPos.xyz - i.wpos);
    float3 Ng = normalize(cross(ddx(i.wpos), ddy(i.wpos)));
    if (dot(Ng, V) < 0.0) Ng = -Ng;
    float3 N = normalize(i.nrm.xyz);
    if (dot(N, V) < 0.0) N = normalize(N - 2.0 * dot(N, V) * V);
    N = normalize(N + Ng);
    // A leaf never gets a traced reflection: nothing that fine could show one.
    return float4(octEnc(N), packRoughMetal(0.6, 0.0), viewDepthOf(i.wpos));
}

float4 PSPreBark(VSOut i) : SV_Target
{
    fadeClip(i.tint.w, i.clip.xy);
    float3 N = normalize(i.nrm.xyz);
    float rough = 0.9, metal = 0.0;
    float3 ignored = 1.0;
    applyWeatherSurface(ignored, rough, metal, N, i.wpos);
    return float4(octEnc(N), packRoughMetal(max(rough, 0.34), metal), viewDepthOf(i.wpos));
}

// ------------------------------------------------------------- leaf shading --
struct Leaf
{
    float3 N;          // shading normal, bent towards the crown's own shape
    float3 Nf;         // the blade's side that faces the eye
    float3 albedo;
    float  rough;
    float  trans;      // how much light comes through
    float  ao;
    float  sky;        // how exposed this blade is: snow, wet
    float  turned;     // 0 green, 1 in its autumn colour
};

float snowNoise(float3 p) { return weatherHash(floor(p.xz * 9.0)) * 0.6 + weatherHash(floor(p.xz * 2.3 + p.y)) * 0.4; }

float3 shadeLeaf(Leaf l, float3 wpos, float2 pixel)
{
    float3 V = normalize(gCamPos.xyz - wpos);
    float3 L = gLightDir.xyz;

    // ---- weather ----
    float wet = saturate(gWet.x) * lerp(0.35, 1.0, l.sky);
    l.albedo *= lerp(1.0, 0.72, wet);
    l.rough   = lerp(l.rough, 0.20, wet * 0.85);
    float cover = saturate(gWet.y);
    float snow = 0.0;
    if (cover > 0.001)
    {
        float up = saturate(l.N.y * 0.75 + 0.35);
        snow = saturate((cover * 1.5 - snowNoise(wpos) * 0.9) * smoothstep(0.35, 0.85, up) * l.sky * 1.3);
        l.albedo = lerp(l.albedo, float3(0.86, 0.89, 0.94), snow);
        l.rough  = lerp(l.rough, 0.85, snow);
        l.trans *= 1.0 - 0.85 * snow;
    }

    float2 screen = gScreenAO.Load(int3((int2)pixel, 0)).rg;
    float ao = l.ao * lerp(1.0, screen.r, 0.65);

    float ndl = dot(l.N, L);
    // The receiver steps towards the light: a blade should be shaded by the
    // crown, not by the proxy card it is itself a part of.
    float sh = shadowFactor(rtOn(RT_SUN) ? wpos : wpos + L * 0.10, l.N, saturate(ndl)) * lerp(1.0, screen.g, 0.5);

    // ---- reflected ----
    float front = saturate((ndl + 0.22) / 1.22);
    // some of the blade's own facet, or every leaf of a crown shades alike
    float facet = saturate(dot(l.Nf, L));
    float diff = lerp(front, facet, 0.45);
    float3 c = l.albedo * (1.0 / PM_PI) * diff * gLightColor.rgb * sh;

    // ---- transmitted: greener and yellower than the face, strongest looking into the sun ----
    float3 tcol = l.albedo * lerp(float3(1.30, 1.45, 0.62), float3(1.45, 1.20, 0.55), l.turned) * l.trans;
    float through = saturate(dot(-l.Nf, L));
    float lobe = pow(saturate(dot(-V, L)), 5.0);
    float back = through * 0.75 + lobe * 0.95 + saturate(-ndl) * 0.12;
    c += tcol * (1.0 / PM_PI) * back * gLightColor.rgb * sh;

    // ---- sky, lamps and the gloss, through the engine's own model ----
    // The bent normal may point away from the eye, which is right for the sky
    // it gathers and nonsense for a reflection: the gloss uses the facet.
    float3 sky = gIrradiance.SampleLevel(gIblSamp, normalize(l.N + l.Nf * 0.35), 0).rgb;
    c += l.albedo * sky * (ao * gIblParams.y);
    // sky light from the far side, filtered by the blade
    c += gIrradiance.SampleLevel(gIblSamp, -l.Nf, 0).rgb * tcol * (0.50 * ao * gIblParams.y);

    Surface s = makeSurface(l.Nf, wpos, 0.0, l.rough, 0.0, ao * ao);
    s.reflectance = 0.36;
    c += evalIBL(s, wpos) * saturate(l.sky * 0.8) * 0.75;
    // A blade is never so flat that it mirrors the sun: its sheen is spread out, and at most
    // about twice as bright as its colour.
    float3 gloss = directLight(s, L, gLightColor.rgb, sh * 0.8);
    float  most = 0.07 * max(gLightColor.r, max(gLightColor.g, gLightColor.b)) + 1e-4;
    c += gloss / (1.0 + max(gloss.r, max(gloss.g, gloss.b)) / most);

    Surface lamp = s;
    lamp.roughness = max(s.roughness, 0.68);
    lamp.baseColor = l.albedo;
    lamp.N = normalize(l.N + l.Nf * 0.6);
    c += evalPunctualLights(lamp, wpos);

    c += l.albedo * gWet.z * float3(0.55, 0.60, 0.75) * (0.45 + 0.55 * saturate(l.N.y * 0.5 + 0.5)) * l.ao;
    c = applyWaterLight(c, wpos, l.N, sh);
    return applyFog(c, wpos);
}

float4 PSLeaf(VSOut i, out uint cov : SV_Coverage) : SV_Target
{
    fadeClip(i.tint.w, i.clip.xy);
    cov = coverageMask(leafAlpha(i));
    if (cov == 0u) discard;
    float4 tex = gLeafC.Sample(gTreeWrap, i.uv);
    float2 nxy = gLeafN.Sample(gTreeWrap, i.uv).rg * 2.0 - 1.0;
    float4 dat = gLeafD.Sample(gTreeWrap, i.uv);

    float3 V  = normalize(gCamPos.xyz - i.wpos);
    float3 Ng = normalize(cross(ddx(i.wpos), ddy(i.wpos)));
    if (dot(Ng, V) < 0.0) Ng = -Ng;
    float3 Nb = normalize(i.nrm.xyz);
    float3 T  = normalize(i.tan.xyz - Nb * dot(Nb, i.tan.xyz));
    float3 B  = cross(Nb, T) * i.tan.w;
    // which face of the card is this
    float3 Tc = normalize(i.tan.xyz - Ng * dot(Ng, i.tan.xyz));
    bool under = dot(Nb, Ng) < -0.05;
    float2 nn = under ? -nxy : nxy;
    float3 relief = T * nxy.x + B * nxy.y;
    float3 reliefF = Tc * nn.x + (cross(Ng, Tc) * (under ? -i.tan.w : i.tan.w)) * nn.y;

    Leaf l;
    l.N  = normalize(Nb + relief * 0.75);
    l.Nf = normalize(Ng + reliefF * 0.9);

    float3 c = tex.rgb;
    // blade to blade, branch to branch, tree to tree
    float hue = i.var.y * 2.0 - 1.0;
    c *= lerp(1.0, hue > 0.0 ? float3(1.22, 1.08, 0.80) : float3(0.78, 0.88, 0.94), abs(hue));
    c *= i.leaf.rgb * (0.90 + 0.20 * i.var.x);
    int slice = (int)i.uv.z;
    l.turned = 0.0;
    if (isLying(slice))
    {
        // painted grey, or as a mixed street; the light and dark of the picture stay
        float m = slice == SLICE_BED ? 2.5 : 3.6;      // the bed: kBedGain of NySeasonsLeaves.cpp
        c = tex.rgb * m * i.tint.rgb * lerp(0.80, 1.20, i.var.x);
        l.turned = 1.0;
    }
    else if (isTwig(slice))
        c = leafPaint(c, i.tint.x, leafNumber(i.uv), i.var.x, i.var.w, l.turned);
    else
        c = lerp(c, tex.rgb * i.tint.rgb, dat.a);
    if (under && (slice < SLICE_FLOWERS || isTwig(slice)))               // the pale underside
        c = lerp(c, dot(c, float3(0.3, 0.6, 0.1)) * float3(1.05, 1.12, 0.92) + 0.012, 0.35);

    float depth = i.var.w;
    float outer = smoothstep(0.35, 1.0, depth);
    l.albedo = c;
    l.rough  = saturate(dat.r + (under ? 0.15 : 0.0));
    l.trans  = dat.g * 0.95;
    l.ao     = i.nrm.w * lerp(0.75, 1.0, dat.b);
    l.sky    = saturate(i.nrm.w * 1.15) * lerp(0.5, 1.0, outer);

    // Summer's gloss goes first: a leaf that has turned is paper. A lamp never makes one white.
    if (isTwig(slice)) l.rough = max(l.rough, lerp(0.52, 0.72, l.turned));
    if (slice == SLICE_FLOWERS && dat.a > 0.5) l.rough = max(l.rough, 0.55);
    if (isLying(slice)) { l.trans *= slice == SLICE_BED ? 0.0 : 0.12; l.sky = saturate(i.nrm.w * 1.1); l.N = normalize(l.N + l.Nf); }
    return float4(shadeLeaf(l, i.wpos, i.clip.xy), 1.0);
}

// -------------------------------------------------------------------- bark --
float4 PSBark(VSOut i) : SV_Target
{
    fadeClip(i.tint.w, i.clip.xy);
    int slice = (int)i.uv.z;
    float3 N = normalize(i.nrm.xyz);
    float3 T = normalize(i.tan.xyz - N * dot(N, i.tan.xyz));
    float3 B = cross(N, T) * i.tan.w;
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float  dist = distance(gCamPos.xyz, i.wpos);

    float3 uv = i.uv;
    // Offset mapping, two steps, close up only: furrows that the light alone
    // cannot tell from paint at arm's length.
    float near = saturate((9.0 - dist) / 5.0);
    if (near > 0.0)
    {
        float3 Vt = float3(dot(V, T), dot(V, B), max(dot(V, N), 0.25));
        float2 perUv = 1.0 / max(float2(length(ddx(uv.xy)) + length(ddy(uv.xy)), 1.0), 1e-5);
        float depthM = (slice == 1 ? 0.020 : slice == 2 ? 0.014 : slice == 6 ? 0.016 : 0.006) * near;
        float2 scale = float2(1.0 / 0.75, 1.0 / 1.5);
        [unroll] for (int k = 0; k < 2; ++k)
        {
            float h = gBarkD.Sample(gTreeWrap, uv).b - 0.8;
            uv.xy += Vt.xy / Vt.z * h * depthM * scale * 0.5;
        }
    }

    float3 c = gBarkC.Sample(gTreeWrap, uv).rgb;
    float2 nxy = gBarkN.Sample(gTreeWrap, uv).rg * 2.0 - 1.0;
    float3 d = gBarkD.Sample(gTreeWrap, uv).rgb;
    float  nz = sqrt(saturate(1.0 - dot(nxy, nxy)));
    N = normalize(T * nxy.x + B * nxy.y + N * nz);

    float rough = d.r, ao = d.g * saturate(i.nrm.w), metal = 0.0;

    if (slice < 4)
    {
        // Large scale: no two metres of a trunk are the same age or the same wet.
        float m = sin(i.wpos.y * 1.7 + i.leaf.w * 40.0 + sin(i.wpos.x * 5.0) + sin(i.wpos.z * 4.3)) * 0.5 + 0.5;
        c *= lerp(0.86, 1.10, m) * (0.92 + 0.16 * i.leaf.w);
        // splashed soil and algae at the foot
        float y = i.var.z;
        float foot = saturate(1.0 - y / 0.55) * saturate(0.55 + 0.9 * (d.b - 0.4) + 0.3 * m);
        c = lerp(c, c * float3(0.62, 0.55, 0.46), foot * 0.75);
        float moss = saturate(1.2 - y / 1.6) * saturate(N.z * 0.8 + 0.25) * saturate(1.25 - d.b * 1.1) * saturate(m * 1.3 - 0.25);
        c = lerp(c, float3(0.085, 0.105, 0.035), moss * 0.65);
        rough = lerp(rough, 0.95, moss);
    }
    applyWeatherSurface(c, rough, metal, N, i.wpos);
    if (slice != 5 && slice != 4) rough = max(rough, 0.34);     // wood drinks: it goes dark, never mirror wet
    if (slice == 5) { metal = 0.0; }
    float3 o = shadeSurface(N, i.wpos, c, rough, metal, ao, i.clip.xy, 0.0);
    return float4(applyFog(o, i.wpos), 1.0);
}

// --------------------------------------------------------------- impostors --
// Eight views round the tree. The card faces the eye and stays upright; the two
// nearest views are mixed by the same dither the levels fade with.
struct ImpOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 uv0  : TEXCOORD1;
    float3 uv1  : TEXCOORD2;
    nointerpolation float3 right : TEXCOORD3;
    nointerpolation float3 toEye : TEXCOORD4;
    nointerpolation float4 mixf  : TEXCOORD5;   // x weight of the second view, y fade, z seed
    nointerpolation float4 leaf  : TEXCOORD6;   // w: fallen
    nointerpolation float  kind  : TEXCOORD7;   // the kind + how far it has turned
};

struct ImpIn
{
    float4 i0 : TEXCOORD4;
    float4 i1 : TEXCOORD5;
    float4 i2 : TEXCOORD6;
    float4 i3 : TEXCOORD7;     // x slice, y size in metres (unscaled), z kind + turn, w fade
    float4 i4 : TEXCOORD8;
    uint   id : SV_VertexID;
};

ImpOut VSImpostor(ImpIn v)
{
    ImpOut o;
    float2 q = float2((v.id & 1) ? 1.0 : 0.0, (v.id & 2) ? 0.0 : 1.0);      // x left to right, y up
    float2 to = gCamPos.xz - v.i0.xz;
    float2 e = normalize(to + 1e-4);
    // the eye, in the tree's own frame: undo the yaw
    float2 le = float2(e.x * v.i1.y - e.y * v.i1.x, e.x * v.i1.x + e.y * v.i1.y);
    float az = atan2(le.x, le.y) / 6.2831853 * 8.0;
    if (az < 0.0) az += 8.0;
    float k0 = floor(az);
    float f = az - k0;
    int a = (int)k0 & 7, b = (a + 1) & 7;

    float3 right = float3(-e.y, 0.0, e.x);
    float size = v.i3.y;
    float3 p = v.i0.xyz + right * ((q.x - 0.5) * size * v.i1.z) + float3(0.0, q.y * size * v.i0.w, 0.0);
    // the lean, as one shear
    float k = q.y;
    p.xz += v.i2.xy * (k * k * size * v.i0.w * 0.5);
    float2 cell = float2(0.25, 0.5);
    float2 uv = float2(q.x, 1.0 - q.y);
    uv = lerp(0.004, 0.996, uv);
    o.uv0 = float3((float2(a & 3, a >> 2) + uv) * cell, v.i3.x);
    o.uv1 = float3((float2(b & 3, b >> 2) + uv) * cell, v.i3.x);
    o.wpos = p;
    o.right = right;
    o.toEye = float3(e.x, 0.0, e.y);
    o.mixf = float4(smoothstep(0.15, 0.85, f), v.i3.w, v.i2.w, size * v.i0.w);
    o.leaf = v.i4;
    o.kind = v.i3.z;
    o.clip = mul(float4(p, 1.0), gViewProj);
    return o;
}

float3 impUv(ImpOut i)
{
    float n = ditherNoise(i.clip.yx + 17.0);
    return n < i.mixf.x ? i.uv1 : i.uv0;
}

float impAlpha(ImpOut i)
{
    float a0 = gImpC.Sample(gTreeClamp, i.uv0).a, a1 = gImpC.Sample(gTreeClamp, i.uv1).a;
    float n = ditherNoise(i.clip.yx + 17.0);
    float a = n < i.mixf.x ? a1 : a0;
    a = (a - 0.5) / max(max(fwidth(a0), fwidth(a1)), 1e-3) + 0.5;
    if (i.leaf.w > 0.004)
    {
        // Holes the size of a twig where the leaves are down; the wood stays.
        float3 uv = n < i.mixf.x ? i.uv1 : i.uv0;
        if (gImpD.SampleLevel(gTreeClamp, uv, 0).a > 0.5 && weatherHash(floor(uv.xy * float2(4.0, 2.0) * 72.0) + i.mixf.z * 91.0) <= i.leaf.w) a = 0.0;
    }
    return a;
}

float3 impNormal(ImpOut i, float3 uv)
{
    float2 n = gImpN.Sample(gTreeClamp, uv).rg * 2.0 - 1.0;
    float nz = sqrt(saturate(1.0 - dot(n, n)));
    return normalize(i.right * n.x - float3(0, 1, 0) * n.y + i.toEye * nz);
}

float4 PSPreImpostor(ImpOut i, out uint cov : SV_Coverage) : SV_Target
{
    fadeClip(i.mixf.y, i.clip.xy);
    cov = coverageMask(impAlpha(i));
    if (cov == 0u) discard;
    float3 N = impNormal(i, impUv(i));
    return float4(octEnc(N), packRoughMetal(0.8, 0.0), viewDepthOf(i.wpos));
}

float4 PSImpostor(ImpOut i, out uint cov : SV_Coverage) : SV_Target
{
    fadeClip(i.mixf.y, i.clip.xy);
    cov = coverageMask(impAlpha(i));
    if (cov == 0u) discard;
    float3 uv = impUv(i);
    float3 c = gImpC.Sample(gTreeClamp, uv).rgb;
    float4 d = gImpD.Sample(gTreeClamp, uv);
    Leaf l;
    l.N = impNormal(i, uv);
    l.Nf = normalize(l.N + i.toEye);
    // no leaf can be told from here, but the patches of a turning crown can
    float2 cell = uv.xy * float2(4.0, 2.0);
    float2 spot = float2(weatherHash(floor(cell * 90.0) + i.mixf.z * 91.0), weatherHash(floor(cell * 23.0) + i.mixf.z * 47.0));
    float2 mid = frac(cell) - float2(0.5, 0.45);
    c *= lerp(1.0, i.leaf.rgb, d.a);
    l.albedo = lerp(c, leafPaint(c, i.kind, spot.x, spot.y, saturate(length(mid) * 2.4), l.turned), d.a);
    l.rough = d.r;
    l.trans = d.g * d.a * 0.8;
    l.ao = d.b;
    l.sky = saturate(d.b * 1.2);
    // The card has no depth of its own, so the crown's far side gets the shadow
    // the near side casts: half way into the crown is where it is looked up.
    return float4(shadeLeaf(l, i.wpos - i.toEye * (i.mixf.w * 0.18), i.clip.xy), 1.0);
}
