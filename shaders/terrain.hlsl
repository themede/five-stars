// =============================================================================
//  terrain.hlsl - the ground of the city, nine painted layers deep.
//
//  Two masks say what grows and what is trodden (world/Terrain.cpp paints them),
//  and every border between two layers is decided by which of the two stands
//  higher at that pixel - so soil runs between stones, leaves lie on top and the
//  turf breaks up into tufts, rather than everything dissolving into everything.
//
//  Paving is not a blended layer. It is laid block by block: the lattice is found
//  analytically, a block is present when its CENTRE is on the path, and it wears
//  a tint of its own - which is why no block is ever cut in half by the edge of a
//  walk and why a hundred metres of them never repeat.
//
//  grass.hlsl includes this file with PM_TERRAIN_SHARED defined, for the masks and
//  the colour of the turf: the blades and the ground under them have to agree.
// =============================================================================
#ifndef PM_TERRAIN_HLSL
#define PM_TERRAIN_HLSL

#include "pbr.hlsli"

cbuffer CBTerrain : register(b11)
{
    float4 gTerMap;          // x 1/(2 half size), y unused, zw plaza centre
    float4 gTerPlaza;        // x radius, y has one, z sand from, w sand full
    float4 gTerRange;        // metres the signed masks span: path, hard, prop; w 1 / grass draw distance
    float4 gTerLayer[16];    // xy tiles per metre, z relief in metres
    float4 gTerMean[16];     // linear mean colour of the set
    float4 gTerArea;         // xy middle of the square, z 1 when laid over somebody else's paving, w lawn height
    float4 gTerSeason;       // x how much of the leaf litter lies, y how far the grass is straw, z metres the height spans, w leaves down
};

Texture2DArray gTerAlbedo : register(t10);   // rgb colour, a height
Texture2DArray gTerSurf   : register(t11);   // rg normal xy, b roughness, a occlusion
Texture2D      gTerC0     : register(t12);   // path, hard, prop distances, gravel (of an overlay: height)
Texture2D      gTerC1     : register(t13);   // turf, wear, litter, wild
Texture2D      gTerNoise  : register(t14);   // three tiling noises and a white one
Texture2D      gTerLeaf   : register(t17);   // of an overlay: root of the colour of fallen leaves, how thick they lie
SamplerState   gTerWrap   : register(s4);
SamplerState   gTerClamp  : register(s5);

#define L_SOIL    0
#define L_DIRT    1
#define L_GRAVEL  2
#define L_LITTER  3
#define L_TURF    4
#define L_HEX     5
#define L_SETT    6
#define L_SANDDRY 7
#define L_SANDWET 8

bool   terLaid()       { return gTerArea.z > 0.5; }
float2 terUV(float2 p) { return (p - gTerArea.xy) * gTerMap.x + 0.5; }
float4 terFields(float2 p) { return gTerC0.SampleLevel(gTerClamp, terUV(p), 0) * float4(gTerRange.xyz, 1.0); }
float4 terCover(float2 p)  { return gTerC1.SampleLevel(gTerClamp, terUV(p), 0); }

// How high an overlay is drawn, from the fields at the place.
float  terLand(float4 fields) { return fields.w * gTerSeason.z; }

float  terHash(float2 p) { return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453); }
float2 terHash2(float2 p) { return frac(sin(float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3)))) * 43758.5453); }

// The colour of the grass at a place: wet hollows, sunburnt rises, the odd patch
// somebody has fed. Linear albedo, the mean over a whole tuft. `lod` is the mip of
// the noise, zero in the vertex shader.
float3 turfTint(float2 p, float lod, float wear, float wild)
{
    float3 a = gTerNoise.SampleLevel(gTerWrap, p * 0.0197, lod - 2.0).rgb;       // ~13 m
    float3 b = gTerNoise.SampleLevel(gTerWrap, p * 0.0830, lod).rgb;             // ~3 m
    float3 c = gTerNoise.SampleLevel(gTerWrap, p * 0.3700, lod + 2.0).rgb;       // ~70 cm
    float dry  = saturate((a.r - 0.50) * 3.4 + (b.g - 0.5) * 1.7 + (c.r - 0.5) * 0.8 + wear * 0.85 + gTerSeason.y * 0.55);
    float lush = saturate((0.52 - a.g) * 3.6 + (b.r - 0.5) * 1.5 + 0.35);
    float3 col = float3(0.074, 0.122, 0.021);
    if (terLaid())                              // a park's lawn is wide enough for weather of its own
    {
        float3 e = gTerNoise.SampleLevel(gTerWrap, p * 0.0071 + 0.37, lod - 3.0).rgb;     // ~35 m
        dry = saturate(dry + (e.b - 0.52) * 2.1); lush = saturate(lush + (0.48 - e.r) * 1.8 - 0.15);
        col *= 1.12;
    }
    col = lerp(col, float3(0.037, 0.092, 0.015), lush);
    col = lerp(col, float3(0.150, 0.142, 0.042), dry * 0.80);
    col = lerp(col, float3(0.110, 0.134, 0.036), saturate(wild) * 0.35);
    col *= 0.80 + 0.40 * c.b;
    return col;
}

// One tap of the cascade a point lands in. For things too small or too many to
// deserve the filtered shadow: the glow of far turf, and every blade of grass.
float terCheapShadow(float3 wpos)
{
    float viewZ = dot(wpos - gCamPos.xyz, gCamFwd.xyz);
    if (viewZ > gCascadeSplits.w) return 1.0;
    int c = selectCascade(viewZ);
    float4 lp = mul(float4(wpos + float3(0, cascadeTexel(c) * 1.5, 0), 1.0), gLightViewProj[c]);
    float3 sp = lp.xyz / max(lp.w, 1e-5);
    float2 uv = float2(sp.x * 0.5 + 0.5, -sp.y * 0.5 + 0.5);
    if (any(uv < 0.0) || any(uv > 1.0) || sp.z > 1.0) return 1.0;
    float s = 0.0;
    const float2 o = float2(0.9, 0.35) / SHADOW_SIZE;
    s += gShadowMap.SampleCmpLevelZero(gShadowSamp, float3(uv + o, (float)c), sp.z - 0.0006);
    s += gShadowMap.SampleCmpLevelZero(gShadowSamp, float3(uv - o, (float)c), sp.z - 0.0006);
    s += gShadowMap.SampleCmpLevelZero(gShadowSamp, float3(uv + float2(-o.y, o.x), (float)c), sp.z - 0.0006);
    s += gShadowMap.SampleCmpLevelZero(gShadowSamp, float3(uv + float2(o.y, -o.x), (float)c), sp.z - 0.0006);
    s *= 0.25;
    float fade = saturate((gCascadeSplits.w - viewZ) / (gCascadeSplits.w * 0.12));
    return lerp(1.0, lerp(1.0, s, fade), gLightColor.w);
}

// Snow lying at a place, 0..1, before anything asks how high the thing is.
float terSnow(float2 p)
{
    float cover = saturate(gWet.y);
    if (cover < 0.001) return 0.0;
    float n = gTerNoise.SampleLevel(gTerWrap, p * 0.061, 0).g * 0.6 + gTerNoise.SampleLevel(gTerWrap, p * 0.43, 0).b * 0.4;
    return smoothstep(0.02, 0.90, cover * 1.42 - n * (0.62 - 0.30 * cover));
}

float2 terOct(float3 n)
{
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;
}

#ifdef PM_LAWN
// A lawn out in the city is this ground near by and a painted sheet from further off
// (lawn.hlsl): grain by grain one gives way to the other.
float lawnThere(float3 wpos, float2 pixel)
{
    float d = distance(gCamPos.xyz, wpos);
    return d < PM_LAWN_NEAR ? 1.0 : (PM_LAWN_FAR - d) / (PM_LAWN_FAR - PM_LAWN_NEAR) - frac(52.9829189 * frac(dot(floor(pixel), float2(0.06711056, 0.00583715)))) - 0.001;
}
#endif

#ifndef PM_TERRAIN_SHARED
// ============================================================== the surface ==
struct VSIn  { float3 pos : POSITION; float3 nrm : NORMAL; };
struct VSOut { float4 clip : SV_POSITION; float3 wpos : TEXCOORD0; float3 nrm : TEXCOORD1; };

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.wpos = i.pos;
    o.nrm  = i.nrm;
    o.clip = mul(float4(i.pos, 1.0), gViewProj);
    return o;
}

struct Lay { float3 c; float h; float2 n; float r; float ao; };

Lay layTap(int l, float2 uv, float2 dx, float2 dy)
{
    float4 a = gTerAlbedo.SampleGrad(gTerWrap, float3(uv, (float)l), dx, dy);
    float4 s = gTerSurf.SampleGrad(gTerWrap, float3(uv, (float)l), dx, dy);
    Lay o;
    o.c = a.rgb; o.h = a.a;
    o.n = s.rg * 2.0 - 1.0;
    o.r = s.b; o.ao = s.a;
    return o;
}

// The same tile shifted by a different amount in every patch of a slow noise, and
// cross-faded where two patches meet. Two taps where they do, one where they do not.
Lay layer(int l, float2 p, float2 dx, float2 dy, float k)
{
    float2 sc = gTerLayer[l].xy;
    float v = k * 9.0 + (float)l * 0.37;
    float i = floor(v), f = v - i;
    float w = smoothstep(0.30, 0.70, f);
    float2 uv = p * sc;
    dx *= sc; dy *= sc;
    Lay a = layTap(l, uv + terHash2(float2(i, (float)l)), dx, dy);
    [branch] if (w > 0.002)
    {
        Lay b = layTap(l, uv + terHash2(float2(i + 1.0, (float)l)), dx, dy);
        [branch] if (w < 0.998)
        {
            w = saturate(w + (b.h - a.h) * 0.35 * (1.0 - abs(w * 2.0 - 1.0)));
            a.c = lerp(a.c, b.c, w); a.h = lerp(a.h, b.h, w); a.n = lerp(a.n, b.n, w);
            a.r = lerp(a.r, b.r, w); a.ao = lerp(a.ao, b.ao, w);
        }
        else a = b;
    }
    return a;
}

// Hexagonal blocks 20 cm across, the lattice the set was painted on.
void hexCell(float2 p, out float2 centre, out float2 id, out float edge)
{
    const float W = 0.2, row = 0.17320508;
    float best = 9.0;
    centre = 0; id = 0;
    float j0 = floor(p.y / row);
    [unroll] for (int j = 0; j < 2; ++j)
    {
        float jj = j0 + (float)j;
        float off = (frac(jj * 0.5) > 0.25) ? W * 0.5 : 0.0;
        float ii = floor((p.x - off) / W + 0.5);
        float2 c = float2(off + ii * W, jj * row);
        float d = dot(p - c, p - c);
        if (d < best) { best = d; centre = c; id = float2(ii, jj); }
    }
    float2 a = abs(p - centre);
    edge = min(W * 0.5 - a.x, W * 0.5 - (a.x * 0.5 + a.y * 0.8660254));
}

// Where an overlay ends and the paving it lies on shows: below zero is paving. The
// distance is ragged already (Terrain.cpp); this is the last hand's breadth of it,
// tongues of soil, then crumbs, then single grains. Both passes have to agree to the pixel.
float terHold(float2 p, float path, float2 dx, float2 dy)
{
    // Each turned against the others: the noise repeats, and along an edge that shows.
    const float2x2 B = float2x2(0.80, 0.60, -0.60, 0.80) * 1.37, C = float2x2(0.28, -0.96, 0.96, 0.28) * 2.90;
    float a = gTerNoise.SampleGrad(gTerWrap, p * 0.43, dx * 0.43, dy * 0.43).g;
    float b = gTerNoise.SampleGrad(gTerWrap, mul(B, p), mul(B, dx), mul(B, dy)).r;
    float c = gTerNoise.SampleGrad(gTerWrap, mul(C, p), mul(C, dx), mul(C, dy)).b;
    float g = gTerNoise.SampleGrad(gTerWrap, p * 0.51, dx * 0.51, dy * 0.51).a;      // grains of four millimetres
    float hold = path + (a - 0.5) * 0.12 + (b - 0.5) * 0.13 + (c - 0.5) * 0.09 - 0.035;
    hold = max(hold, path - 0.07);          // past 0.075 there is no paving underneath to show
    return hold + 0.075 * g * g * g;
}

// Fallen leaves, painted: colour, and how much of the pixel is one. Seen from further
// than a leaf is wide it is their share of the ground.
float4 terLeaves(float2 p, float2 dx, float2 dy, out float2 tilt)
{
    tilt = 0.0;
    float4 lf = gTerLeaf.SampleLevel(gTerClamp, terUV(p), 0);
    float amount = lf.a * gTerSeason.w;
    amount *= saturate(gTerNoise.SampleLevel(gTerWrap, p * 0.17, 0).g * 3.2 - 0.85) * 1.15;      // the wind sweeps them together
    if (amount < 0.01) return 0.0;
    float3 colour = lf.rgb * lf.rgb, sum = 0.0;
    float cover = 0.0;
    float foot = max(length(dx), length(dy)) * 9.0;
    float blur = smoothstep(0.30, 0.90, foot);
    [unroll] for (int k = 0; k < 3; ++k)
    {
        float2 q = p * (8.0 + 1.7 * (float)k) + (float)k * 17.31;
        q += (float)k * 0.37 * q.yx * float2(1, -1);
        float2 cell = floor(q), f = frac(q) - 0.5;
        float2 h = terHash2(cell + (float)k * 7.7), h2 = terHash2(cell + 41.0 + (float)k);
        float there = step(h2.x, amount * 0.85);
        f -= (h - 0.5) * 0.42;
        float a = h2.y * 6.2831853, s = sin(a), c = cos(a);
        f = float2(f.x * c - f.y * s, f.x * s + f.y * c);
        float r = length(f * float2(1.0, 1.55)) * (1.0 + 0.16 * sin(atan2(f.y, f.x) * 5.0 + h.x * 6.0));
        float big = lerp(0.36, 0.20, frac(h2.x * 91.7));
        float m = there * smoothstep(big + foot * 0.35, big - foot * 0.35 - 0.02, r);
        // Fresh ones wear the crown's colour, some have gone to straw, most are browning.
        float3 one = lerp(colour, float3(0.250, 0.165, 0.052), step(0.70, h.x) * 0.75);
        one = lerp(one, float3(0.098, 0.056, 0.027), saturate(h.y * 1.7 - 0.35) * 0.9) * lerp(0.60, 1.20, frac(h.x * 7.3)) * (1.0 - 0.35 * exp(-f.y * f.y * 900.0));
        sum = lerp(sum, one, m); cover = max(cover, m);
        tilt = lerp(tilt, (h - 0.5) * 0.7, m);
    }
    float mean = 1.0 - pow(1.0 - amount * 0.85 * 0.17, 3.0);
    return float4(lerp(sum / max(cover, 1e-3), lerp(colour, float3(0.110, 0.066, 0.030), 0.45) * 0.85, blur), lerp(cover, mean, blur));
}

struct Ground
{
    float3 c; float h; float2 n; float r; float ao;
    float porous;      // how much of a film of water it drinks
    float turf;        // how much of the pixel is grass
    float paved;
};

Ground evalGround(float3 wpos, float dist, float2 dx, float2 dy)
{
    const float2 p = wpos.xz;
    float4 f0 = terFields(p);
    float4 c1 = gTerC1.Sample(gTerClamp, terUV(p));
    float3 nA = gTerNoise.SampleGrad(gTerWrap, p * 0.071, dx * 0.071, dy * 0.071).rgb;
    float3 nB = gTerNoise.SampleGrad(gTerWrap, p * 0.39, dx * 0.39, dy * 0.39).rgb;
    float3 nC = gTerNoise.SampleGrad(gTerWrap, p * 2.10, dx * 2.10, dy * 2.10).rgb;
    float nLod = max(log2(max(dist, 1.0) * 0.012), 0.0);

    // ---- cover -------------------------------------------------------------
    float shore = waterExists() && !terLaid() ? waterShoreDist(p) + (nA.r - 0.5) * 6.0 + (nB.g - 0.5) * 2.6 : -100.0;
    float sand  = smoothstep(gTerPlaza.z, gTerPlaza.w, shore);
    float wetLine = waterExists() && !terLaid() ? smoothstep(0.34, 0.02, wpos.y - gWaterParams.x + (nB.r - 0.5) * 0.16) * sand : 0.0;

    float turf  = saturate(c1.r * 1.12 + (nC.g - 0.5) * 0.55 * smoothstep(0.02, 0.2, c1.r) * smoothstep(1.0, 0.7, c1.r));
    float wear  = saturate(c1.g + (nC.r - 0.5) * 0.35 * c1.g);
    float litter = saturate(c1.b * 1.45 - 0.15 + (nB.b - 0.5) * 0.8 * c1.b + (nC.b - 0.5) * 0.35 * c1.b) * gTerSeason.x;
    float gravel = terLaid() ? 0.0 : saturate(f0.w);
    // the strip where a lawn meets stone or a wall is never quite grass
    float rim = saturate(1.0 - min(abs(f0.x + 0.04) / 0.14, max(f0.y, 0.0) / 0.14)) * saturate(nB.g * 2.2 - 0.5);

    float w[6];
    w[L_SOIL]   = (1.0 - turf) * (1.0 - wear) * (1.0 - gravel) * (1.0 - sand) * (1.0 - 0.75 * litter) + rim * 0.45;
    w[L_DIRT]   = (1.0 - turf) * wear * (1.0 - gravel * 0.8) * (1.0 - sand);
    w[L_GRAVEL] = gravel * (1.0 - turf) * (1.0 - sand);
    w[L_LITTER] = litter * (1.0 - sand);
    w[L_TURF]   = turf * (1.0 - sand);
    w[5] = 0.0;

    // ---- by height ---------------------------------------------------------
    const float kContrast[5] = { 0.55, 0.45, 0.75, 0.85, 0.70 };
    float k = nA.b * 0.75 + nA.g * 0.25;
    Lay  ly[5];
    float adj[5];
    float top = -9.0;
    [unroll] for (int i = 0; i < 5; ++i)
    {
        ly[i].c = 0; ly[i].h = 0; ly[i].n = 0; ly[i].r = 1; ly[i].ao = 1;
        adj[i] = -9.0;
        [branch] if (w[i] > 0.012)
        {
            ly[i] = layer(i, p, dx, dy, k);
            adj[i] = w[i] + (ly[i].h - 0.5) * kContrast[i] * saturate(w[i] * 4.0);
            top = max(top, adj[i]);
        }
    }

    Ground g;
    g.c = 0; g.h = 0; g.n = 0; g.r = 0; g.ao = 0; g.porous = 0; g.turf = 0; g.paved = 0;
    float sum = 1e-5;
    float3 tint = turfTint(p, nLod, c1.g, c1.a);
    [unroll] for (int j = 0; j < 5; ++j)
    {
        float b = max(adj[j] - (top - 0.20), 0.0);
        if (b <= 0.0) continue;
        float3 c = ly[j].c;
        if (j == L_TURF)
        {
            // The set carries variation; the colour is the one the blades wear.
            float3 ratio = c / gTerMean[L_TURF].rgb;
            float lum = dot(ratio, float3(0.3, 0.6, 0.1));
            c = tint * lerp(lum.xxx, ratio, 0.55);
            g.turf += b;
        }
        else if (j == L_SOIL)   c *= lerp(0.80, 1.22, nA.g) * lerp(float3(1, 1, 1), float3(1.18, 1.05, 0.90), saturate(nB.r * 1.6 - 0.6));
        else if (j == L_DIRT)   c *= lerp(0.74, 1.10, nA.r) * lerp(0.85, 1.10, nB.g);
        else if (j == L_GRAVEL) c *= lerp(0.70, 1.02, nA.g);
        else                    c *= lerp(0.72, 1.18, nB.r);
        g.c += c * b; g.h += ly[j].h * b; g.n += ly[j].n * b; g.r += ly[j].r * b; g.ao += ly[j].ao * b;
        sum += b;
    }
    float inv = 1.0 / sum;
    g.c *= inv; g.h *= inv; g.n *= inv; g.r *= inv; g.ao *= inv; g.turf *= inv;
    g.porous = 1.0;
    if (sum < 2e-5) { g.c = gTerMean[L_SOIL].rgb; g.r = 0.95; g.ao = 1.0; }

    // ---- leaves ----
    [branch] if (terLaid())
    {
        float2 tilt;
        float4 lf = terLeaves(p, dx, dy, tilt);
        g.c = lerp(g.c, lf.rgb, lf.a); g.n = lerp(g.n, tilt, lf.a); g.r = lerp(g.r, 0.75, lf.a); g.ao = lerp(g.ao, 1.0, lf.a * 0.8); g.h = lerp(g.h, 0.9, lf.a);
        g.turf *= 1.0 - lf.a;
        // Where it runs out over the paving it is only dust.
        g.c = lerp(g.c, gTerMean[L_DIRT].rgb * lerp(0.70, 1.0, nC.g), (1.0 - lf.a) * (1.0 - g.turf) * smoothstep(0.09, 0.0, f0.x) * 0.75);
    }

    // ---- the beach ---------------------------------------------------------
    [branch] if (sand > 0.004)
    {
        Lay d = layer(L_SANDDRY, p, dx, dy, k);
        d.c *= 0.74 * lerp(0.84, 1.10, nA.r) * lerp(0.92, 1.06, nB.b);
        [branch] if (wetLine > 0.004)
        {
            Lay s = layer(L_SANDWET, p, dx, dy, k);
            float t = saturate(wetLine * 1.35 + (s.h - d.h) * 0.25 * (1.0 - wetLine));
            d.c = lerp(d.c, s.c * 0.92, t); d.n = lerp(d.n, s.n, t); d.r = lerp(d.r, lerp(s.r, 0.28, smoothstep(0.55, 1.0, wetLine)), t);
            d.ao = lerp(d.ao, s.ao, t); d.h = lerp(d.h, s.h, t);
        }
        // Soil gives out between the ripples of the first sand, not along a line.
        float t = smoothstep(-0.55, 0.55, sand * 2.0 - 1.0 + (d.h - g.h) * 0.8 + (nC.r - 0.5) * 1.1 + (nB.r - 0.5) * 0.7);
        g.c = lerp(g.c, d.c, t); g.n = lerp(g.n, d.n, t); g.r = lerp(g.r, d.r, t); g.ao = lerp(g.ao, d.ao, t); g.h = lerp(g.h, d.h, t);
        g.turf *= 1.0 - t;
        g.porous = lerp(g.porous, 0.85, t);
    }

    // ---- paving, one block at a time ---------------------------------------
    [branch] if (f0.x < 0.30 && !terLaid())
    {
        float2 rel = p - gTerMap.zw;
        float rr = length(rel);
        bool plaza = gTerPlaza.y > 0.5 && rr < gTerPlaza.x + 0.02;
        Lay b; float present; float inside; float2 id;
        float tone; float relief;

        [branch] if (plaza)
        {
            // Setts in rings. Every ring holds a whole number of them, and each
            // is one of sixty four stones of the atlas.
            const float H = 0.117, L = 0.162;
            float ring = floor(rr / H), rm = (ring + 0.5) * H;
            float n = max(floor(6.2831853 * rm / L), 6.0);
            float2 R = rel / max(rr, 1e-3), T = float2(-R.y, R.x);
            float u = (atan2(rel.y, rel.x) * 0.15915494 + 0.5 + terHash(float2(ring, 3.0))) * n;
            float cell = floor(u);
            cell = fmod(cell, n);
            id = float2(cell, ring);
            float2 at = floor(terHash2(id + 0.5) * 7.999);
            float2 lo = float2(frac(u), frac(rr / H));
            float arc = 6.2831853 * rm / n;
            float2 gx = float2(dot(dx, T) / arc, dot(dx, R) / H) / 8.0, gy = float2(dot(dy, T) / arc, dot(dy, R) / H) / 8.0;
            b = layTap(L_SETT, (at + lo) / 8.0, gx, gy);
            b.n = b.n.x * T + b.n.y * R;
            inside = gTerPlaza.x - rm;
            present = (rm < gTerPlaza.x - 0.02) ? 1.0 : 0.0;
            tone = lerp(0.80, 1.16, terHash(id + 7.0));
            relief = gTerLayer[L_SETT].z;
            // a darker course every so often, the way it is laid
            float band = fmod(ring, 12.0);
            if (band > 10.5 || ring > gTerPlaza.x / H - 3.2) tone *= 0.66;
        }
        else
        {
            float2 c; float e;
            hexCell(p, c, id, e);
            b = layTap(L_HEX, p * gTerLayer[L_HEX].xy, dx * gTerLayer[L_HEX].xy, dy * gTerLayer[L_HEX].xy);
            float2 cr = c - gTerMap.zw;
            inside = -terFields(c).x;
            present = (inside > 0.045 && (gTerPlaza.y < 0.5 || length(cr) > gTerPlaza.x + 0.10)) ? 1.0 : 0.0;
            tone = lerp(0.80, 1.17, terHash(id));
            b.c *= lerp(float3(1.05, 1.0, 0.93), float3(0.95, 1.0, 1.06), terHash(id + 31.0));
            relief = gTerLayer[L_HEX].z;
        }

        [branch] if (present > 0.5)
        {
            float3 c = b.c * tone;
            // what a walk collects: soot in the lows, a bleached middle, old spills
            float grime = saturate((nA.r - 0.46) * 2.4) * 0.40 + saturate((nB.g - 0.55) * 2.2) * 0.22;
            c *= 1.0 - grime * 0.55;
            c = lerp(c, c * float3(1.08, 1.02, 0.94), saturate(nA.g * 1.8 - 0.8));
            float stain = smoothstep(0.64, 0.74, nB.b + (nC.r - 0.5) * 0.10) * smoothstep(0.5, 0.62, nA.b);
            c *= 1.0 - 0.32 * stain;
            // chewing gum, trodden black
            float2 gc = floor(p / 0.42), gp = (gc + 0.2 + 0.6 * terHash2(gc)) * 0.42;
            float gum = smoothstep(0.017, 0.013, length(p - gp) * (1.0 + 0.25 * (nC.g - 0.5))) * step(0.62, terHash(gc + 11.0)) * saturate(1.0 - dist * 0.05);
            c = lerp(c, float3(0.030, 0.029, 0.028), gum * 0.75);

            // Soil and dust drift over the last rows, and settle into the joints.
            float drift = smoothstep(0.42, 0.02, inside + (nB.r - 0.5) * 0.55 + (nC.b - 0.5) * 0.16);
            float hb = (b.h - 0.5) * relief;
            float hs = (g.h - 0.5) * 0.010 + lerp(-0.020, 0.0085, drift);
            float t = smoothstep(-0.0032, 0.0032, hb - hs);
            g.c = lerp(g.c, c, t); g.n = lerp(g.n, b.n, t); g.r = lerp(g.r, b.r, t); g.ao = lerp(g.ao, b.ao, t); g.h = lerp(g.h, b.h, t);
            g.turf *= 1.0 - t;
            g.porous = lerp(g.porous, 0.35, t);
            g.paved = t;
            // dust film
            g.c = lerp(g.c, gTerMean[L_DIRT].rgb * 0.62, 0.38 * drift * t);
            g.r = lerp(g.r, 0.92, 0.5 * drift * t);
        }
    }

    // ---- moisture and shadow in the corners --------------------------------
    float foot = min(saturate(f0.z / 0.10), saturate(f0.y / 0.07));
    g.ao *= lerp(0.58, 1.0, foot);
    float edgeDamp = exp(-max(f0.x, 0.0) * 11.0) * (1.0 - g.paved) + (1.0 - saturate(f0.y / 0.25)) * 0.6;
    float damp = saturate(edgeDamp * 0.7 + saturate(nA.g * 2.2 - 1.15) * 0.5 * (1.0 - sand)) * (1.0 - g.paved);
    g.c *= 1.0 - 0.30 * damp;
    g.r *= 1.0 - 0.08 * damp;
    return g;
}

// Water lying on it. `low` is how deep the pixel sits in its own relief.
float poolMask(float3 wpos, float low, float paved, float turf, float up)
{
    const float2 p = wpos.xz;
    float field = streetWaterWeight(wpos);
    float real = 0.0;
    if (field > 0.0)
        real = smoothstep(0.0, 1.8, streetWater(p).x - 0.8 + (low - 0.5) * 3.0) * saturate(up * 6.0 - 5.0) * (1.0 - 0.9 * turf);
    if (field > 0.99) return real;
    float wet = saturate(gWet.x);
    if (wet < 0.15) return real * field;
    float n = gTerNoise.SampleLevel(gTerWrap, p * 0.047, 0).g * 0.62 + gTerNoise.SampleLevel(gTerWrap, p * 0.23, 0).r * 0.38;
    float level = (wet - 0.25) * 0.95 - n * 1.95 + 0.24 - 0.14 * (1.0 - paved);
    float far = smoothstep(0.0, 0.09, level + (low - 0.5) * 0.24) * saturate(up * 6.0 - 5.0) * (1.0 - 0.9 * turf) * lerp(0.8, 1.0, paved);
    return lerp(far, real, field);
}

float3 rainRipples(float2 p, float3 N, float amount)
{
    float2 grad = 0.0;
    [unroll] for (int k = 0; k < 3; ++k)
    {
        float2 cp = p * (2.6 + (float)k * 1.15) + float2((float)k * 3.1, (float)k * 1.7);
        float2 cell = floor(cp);
        float h = terHash(cell + float2((float)k, 2.3));
        float phase = frac(gCamPos.w * (1.15 + 0.22 * (float)k) + h);
        float2 fp = frac(cp) - 0.5 + (terHash2(cell + 5.0) - 0.5) * 0.5;
        float d = length(fp) + 1e-4;
        grad += fp / d * sin((d - phase * 0.58) * 40.0) * exp(-d * 8.5) * (1.0 - phase);
    }
    return normalize(N + float3(grad.x, 0.0, grad.y) * 0.16 * amount);
}

float4 PSMain(VSOut i) : SV_Target
{
    const float2 p = i.wpos.xz;
    const float2 dx = ddx(p), dy = ddy(p);
    const float dist = distance(gCamPos.xyz, i.wpos);
#ifdef PM_LAWN
    clip(lawnThere(i.wpos, i.clip.xy));
#endif
    [branch] if (terLaid())
        clip(terHold(p, terFields(p).x, dx, dy));
    float3 Ng = normalize(i.nrm);
    float3 V = normalize(gCamPos.xyz - i.wpos);

    Ground g = evalGround(i.wpos, dist, dx, dy);

    // The map's x and y run along world +X and +Z, so the frame needs no tangent.
    float3 N = normalize(float3(g.n.x, sqrt(saturate(1.0 - dot(g.n, g.n))), g.n.y) + float3(Ng.x, 0.0, Ng.z) * 1.0);

    // Between blades the sky does not reach the ground; where there are no blades
    // drawn any more, the set has to look like the tops of them instead.
    float near = saturate(1.0 - (dist * gTerRange.w - 0.40) / 0.55);
    float graze = 1.0 - saturate(V.y * 1.6);
    g.ao *= lerp(1.0, lerp(1.0, 0.60, near), g.turf);
    g.c  *= lerp(1.0, lerp(1.0 + 0.16 * graze, 0.46, near), g.turf);
    g.r   = lerp(g.r, 0.95, g.turf * near);

    float3 base = g.c;
    float rough = g.r;
    float ao = g.ao;

    // ---- weather -----------------------------------------------------------
    float wet = saturate(gWet.x);
    if (wet > 0.01 || gPuddle.y > 0.0)      // puddles outlive the film
    {
        base *= lerp(1.0, lerp(0.64, 0.46, g.porous), wet);
        rough = lerp(rough, lerp(0.26, 0.58, g.porous), wet * 0.9);
        float pool = poolMask(i.wpos, 1.0 - g.h, g.paved, g.turf, Ng.y);
        float field = streetWaterWeight(i.wpos);
        float2 sw = field > 0.0 ? streetWater(p) : 0.0;
        base = underStreetWater(base, lerp(4.0, sw.x, field), pool);
        rough = lerp(rough, 0.035, pool);
        churnedWater(base, rough, p, sw.y * field, pool);
        ao = lerp(ao, 1.0, pool);
        N = normalize(lerp(N, float3(0, 1, 0), pool * 0.94));
        float rain = saturate(gAtmos.z) * wet * saturate(1.0 - (dist - 8.0) / 26.0);
        if (rain > 0.002) N = rainRipples(p, N, rain * 0.12 * (1.0 - pool));
        if (pool > 0.002)
        {
            float2 slope = streetRipples(p, saturate(gAtmos.z), sw.y * field, sqrt(max(length(dx) * length(dy), 1e-10)));
            N = normalize(N + float3(slope.x, 0.0, slope.y) * pool);
        }
    }
    float snowAmt = terSnow(p);
    float snow = 0.0;
    if (snowAmt > 0.001)
    {
        snow = saturate(snowAmt * 1.75 - g.h * 0.95 * (1.0 - snowAmt) - 0.30 * g.paved * (1.0 - snowAmt)) * saturate(Ng.y * 3.0 - 1.8);
        float melt = saturate((gAtmos.y + 1.5) / 5.0);
        float sparkle = gTerNoise.Sample(gTerWrap, p * 3.7).a;
        base = lerp(base, lerp(float3(0.70, 0.73, 0.78), float3(0.50, 0.53, 0.57), melt), snow);
        rough = lerp(rough, lerp(0.82 - 0.35 * step(0.985, sparkle) * saturate(1.0 - dist * 0.08), 0.30, melt), snow);
        float3 soft = normalize(float3((gTerNoise.Sample(gTerWrap, p * 0.9).r - 0.5) * 0.22, 1.0, (gTerNoise.Sample(gTerWrap, p * 0.9 + 0.37).r - 0.5) * 0.22));
        N = normalize(lerp(N, soft, snow * 0.85));
        ao = lerp(ao, 1.0, snow * 0.7);
    }

    // Cloth, soil and grass have next to no mirror of their own.
    float3 c = shadeSurface(N, i.wpos, base, rough, 0.0, ao, i.clip.xy, 0.0);

    // Far turf still glows with the sun behind it, the way the blades would have.
    float back = pow(saturate(dot(-V, gLightDir.xyz)), 3.0) * g.turf * (1.0 - near) * (1.0 - snow);
    [branch] if (back > 0.01)
        c += turfTint(p, 1.0, 0.0, 0.0) * float3(1.5, 1.35, 0.6) * gLightColor.rgb * (back * 0.34 * saturate(gLightDir.y * 5.0) * terCheapShadow(i.wpos));

    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}

// Depth, geometric normal and the roughness the reflections should trust. The
// layers are not evaluated here: this only has to know a puddle from a lawn.
float4 PSPrepass(VSOut i) : SV_Target
{
    const float2 p = i.wpos.xz;
    const float2 dx = ddx(p), dy = ddy(p);
#ifdef PM_LAWN
    clip(lawnThere(i.wpos, i.clip.xy));
#endif
    [branch] if (terLaid())
        clip(terHold(p, terFields(p).x, dx, dy));
    float3 N = normalize(i.nrm);
    float rough = 0.90;
    float wet = saturate(gWet.x);
    if (wet > 0.01 || gPuddle.y > 0.0)      // puddles outlive the film
    {
        float4 f0 = terFields(p);
        float turf = terCover(p).r;
        float paved = terLaid() ? 0.0 : saturate(-f0.x * 12.0);
        rough = lerp(rough, lerp(0.58, 0.30, paved), wet * 0.9);
        rough = lerp(rough, 0.035, poolMask(i.wpos, 0.5, paved, turf * (1.0 - paved), N.y));
    }
    if (waterExists() && !terLaid())
    {
        float sand = smoothstep(gTerPlaza.z, gTerPlaza.w, waterShoreDist(p));
        rough = lerp(rough, 0.30, sand * smoothstep(0.20, 0.0, i.wpos.y - gWaterParams.x));
    }
    rough = lerp(rough, 0.85, terSnow(p));
    return float4(terOct(N), packRoughMetal(rough, 0.0), dot(i.wpos - gCamPos.xyz, gCamFwd.xyz));
}
#endif // PM_TERRAIN_SHARED
#endif
