// =============================================================================
//  road.hlsl - asphalt, kerbs and sidewalks, and everything on them.
//
//  One surface, one lighting pass. The vertices say WHERE on the street a pixel
//  is (src/world/RoadsLayout); this file decides what it is made of:
//
//    1. the decals that change the ground itself - patches, crazed areas
//    2. the base material, from a small set of painted tiles
//    3. the decals that lie on it - cracks, covers, paint, oil
//    4. water and snow
//
//  Decals are data, not polygons: the list for this square metre is walked and
//  every entry edits the material BEFORE it is lit. Paint therefore wears off the
//  crowns of the very stones it covers, and a puddle fills the hollow a patch
//  settled into.
//
//  Depth: the gutter is real geometry below the ground plane. Its vertices carry
//  the depth of the road plane at the same pixel, so it can not be covered by a
//  terrain that was never cut open for it. See VSRoad.
// =============================================================================
#include "pbr.hlsli"

// ------------------------------------------------------------- resources ----
Texture2DArray gTileA   : register(t10);   // rgb colour, a height
Texture2DArray gTileN   : register(t11);   // rg tangent space normal
Texture2DArray gTileM   : register(t12);   // r roughness, g occlusion
Texture2DArray gTileK   : register(t13);   // r metalness
Texture2D      gControl : register(t14);   // r polish, g oil, b age
Texture2D      gNoise   : register(t15);   // four independent tiling noises
Texture2D      gSymbols : register(t16);   // signed distance sheet
// Three tables, read by index (world/RoadsVisual.cpp, uploadTable).
Texture2D<uint4> gDecals : register(t17);  // three texels to a decal
Texture2D<uint>  gCells  : register(t18);  // one texel to a cell: offset << 8 | count
Texture2D<uint>  gCellIdx : register(t19);
#define TABLE_WIDTH 1536
struct Decal { float2 pos; float2 dir; float2 ext; uint kind; uint seed; float4 p; };
Decal loadDecal(uint entry)
{
    uint i = gCellIdx.Load(int3(entry % TABLE_WIDTH, entry / TABLE_WIDTH, 0)) * 3u;
    int3 at = int3(i % TABLE_WIDTH, i / TABLE_WIDTH, 0);
    uint4 a = gDecals.Load(at), b = gDecals.Load(at + int3(1, 0, 0)), c = gDecals.Load(at + int3(2, 0, 0));
    Decal d;
    d.pos = asfloat(a.xy); d.dir = asfloat(a.zw); d.ext = asfloat(b.xy);
    d.kind = b.z; d.seed = b.w; d.p = asfloat(c);
    return d;
}
SamplerState   gWrapS   : register(s4);
SamplerState   gClampS  : register(s5);

cbuffer CBRoad : register(b11)
{
    float4 gGrid;        // x0, z0, 1/cell, lid height
    float4 gGridDim;     // w, h, kerb top, 0
    float4 gCtl;         // x0, z0, 1/width, 1/height (metres)
    float4 gTile[20];    // x tiles per metre, y height range (m), z height zero, w spare
};

#define MAT_ASPHALT 0
#define MAT_GUTTER  1
#define MAT_KERB    2
#define MAT_WALK    3
#define MAT_PIT     4
#define MAT_IRON    5

#define L_FRESH 0
#define L_WORN  1
#define L_OLD   2
#define L_CRAZE 3
#define L_CONC  4
#define L_CONCW 5
#define L_BLUE  6
#define L_GRAN  7
#define L_SOIL  8

#define K_PATCH  0
#define K_CRAZE  1
#define K_CRACK  2
#define K_TAR    3
#define K_COVER  4
#define K_PLATE  5
#define K_PAINT  6
#define K_SYMBOL 7
#define K_SKID   8
#define K_STAIN  9

// --------------------------------------------------------------- vertices ---
struct RoadIn
{
    float3 pos  : POSITION;
    float4 nrm  : NORMAL;
    float4 tan  : TANGENT;
    float2 uv   : TEXCOORD0;
    float2 sd   : TEXCOORD1;
    float2 slab : TEXCOORD2;
    uint4  mat  : TEXCOORD3;
    float  ramp : TEXCOORD4;
};

struct RoadOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 tan  : TEXCOORD2;
    float4 uvsd : TEXCOORD3;
    float3 slab : TEXCOORD4;    // xy slab, z ramp
    nointerpolation uint4 mat : TEXCOORD5;
};

RoadOut VSRoad(RoadIn i)
{
    RoadOut o;
    precise float3 wp = i.pos;
    precise float4 clip = mul(float4(wp, 1.0), gViewProj);
    float lid = gGrid.w;
    if (wp.y < lid)
    {
        // The depth this pixel's ray has where it crosses the lid plane. The lid
        // is a plane, so this is linear across the triangle and exact.
        precise float camZ = mul(float4(gCamPos.xyz, 1.0), gViewProj).z;
        precise float up = max(gCamPos.y - lid, 0.04);
        clip.z += camZ * (lid - wp.y) / up;
    }
    o.clip = clip;
    o.wpos = wp;
    o.nrm  = i.nrm.xyz;
    o.tan  = i.tan.xyz;
    o.uvsd = float4(i.uv, i.sd);
    o.slab = float3(i.slab, i.ramp);
    o.mat  = i.mat;
    return o;
}

// ------------------------------------------------------------------ tools ---
float hash21(float2 p) { p = frac(p * float2(123.34, 345.45)); p += dot(p, p + 34.345); return frac(p.x * p.y); }
float2 hash22(float2 p) { float n = hash21(p); return float2(n, hash21(p + n + 17.3)); }
float hash11(float n) { return frac(sin(n * 12.9898) * 43758.5453); }

float sdBox2(float2 p, float2 b) { float2 d = abs(p) - b; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0); }

struct Ground
{
    float3 c;        // linear colour
    float  r, m, ao;
    float2 g;        // slope of the surface in the tangent plane
    float  h;        // relief above the mean, metres
    float  pool;     // -1 sheds .. +1 holds water
    float  porous;   // how much the film darkens it
};

// One tile layer without its repeat. Two copies at different offsets, chosen by
// a slow noise and merged where one stands above the other: a stone is never
// cross-faded with another stone, it is either there or it is not.
Ground tileLayer(int layer, float2 uv, float2 dx, float2 dy, float2 off, float4 slow)
{
    float s = gTile[layer].x;
    float2 st = uv * s + off; dx *= s; dy *= s;
    float k = slow.x * 9.0;
    float l = floor(k), f = k - l;
    float2 oa = sin(float2(3.1, 7.7) * (l + 1.0)) * 0.5, ob = sin(float2(3.1, 7.7) * (l + 2.0)) * 0.5;
    float4 a = gTileA.SampleGrad(gWrapS, float3(st + oa, layer), dx, dy);
    float4 b = gTileA.SampleGrad(gWrapS, float3(st + ob, layer), dx, dy);
    float w = smoothstep(0.30, 0.70, f + 0.55 * (b.a - a.a));
    float2 n = lerp(gTileN.SampleGrad(gWrapS, float3(st + oa, layer), dx, dy).rg,
                    gTileN.SampleGrad(gWrapS, float3(st + ob, layer), dx, dy).rg, w) * 2.0 - 1.0;
    float2 ro = lerp(gTileM.SampleGrad(gWrapS, float3(st + oa, layer), dx, dy).rg,
                     gTileM.SampleGrad(gWrapS, float3(st + ob, layer), dx, dy).rg, w);
    float4 c = lerp(a, b, w);
    Ground o;
    o.c = c.rgb; o.r = ro.r; o.ao = ro.g; o.m = 0.0;
    o.g = -n / sqrt(max(1.0 - dot(n, n), 0.12));
    o.h = c.a * gTile[layer].y + gTile[layer].z;
    o.pool = 0.0; o.porous = 1.0;
    return o;
}

Ground mixGround(Ground a, Ground b, float t)
{
    a.c = lerp(a.c, b.c, t); a.r = lerp(a.r, b.r, t); a.m = lerp(a.m, b.m, t); a.ao = lerp(a.ao, b.ao, t);
    a.g = lerp(a.g, b.g, t); a.h = lerp(a.h, b.h, t); a.porous = lerp(a.porous, b.porous, t);
    return a;
}

// What the decal walk needs to know and what it writes.
struct Walk
{
    uint  first, count, at;      // this cell's run of the index
    uint  bit;                   // material mask of this pixel
    float2 p;                    // world xz
    float2 ddxP, ddyP;
    float foot;                  // pixel footprint, metres
    float4 n0, n1, n2;           // noise at three scales: 2.9 m, 0.37 m, 4.5 cm
    float2 warp;                 // crack wander
};

// ------------------------------------------------- ground-changing decals ---
struct PatchInfo { float age; float tone; float2 off; float seal; float2 slope; float walk; float craze; float h; float edge; float hold; };

PatchInfo walkPatches(inout Walk w, float age0)
{
    PatchInfo o;
    o.age = age0; o.tone = 1.0; o.off = 0.0; o.seal = 0.0; o.slope = 0.0; o.walk = 0.0; o.craze = 0.0; o.h = 0.0; o.edge = 0.0; o.hold = 0.0;
    [loop] for (; w.at < w.count; ++w.at)
    {
        Decal d = loadDecal(w.first + w.at);
        uint kind = d.kind & 255u;
        if (kind > K_CRAZE) break;
        if ((((d.kind >> 8) & w.bit) == 0u)) continue;
        float2 rel = w.p - d.pos;
        float2 q = float2(dot(rel, d.dir), dot(rel, float2(-d.dir.y, d.dir.x)));
        if (abs(q.x) > d.ext.x || abs(q.y) > d.ext.y) continue;
        if (kind == K_PATCH)
        {
            float2 wob = (w.n2.xy - 0.5) * 0.006 + (w.n1.yz - 0.5) * 0.012;
            float2 bx = max(d.ext - 0.06, 0.05);
            float sd = sdBox2(q + wob, bx);
            float aa = max(w.foot, 0.004);
            float in0 = 1.0 - smoothstep(-aa, aa, sd);
            float seed = (float)d.seed * 0.00137;
            o.age  = lerp(o.age, d.p.x, in0);
            o.tone = lerp(o.tone, d.p.y, in0);
            o.off  = lerp(o.off, float2(frac(seed * 7.1), frac(seed * 13.7)), step(0.5, in0));
            o.walk = max(o.walk, in0);
            o.hold += in0 * saturate(-d.p.w * 70.0) * 0.5;
            o.h   += in0 * d.p.w;
            o.edge = max(o.edge, 1.0 - smoothstep(0.0, 0.006 + aa, abs(sd)));
            float sealW = d.p.z * (0.55 + 0.9 * w.n1.x);
            if (d.p.z > 0.0) o.seal = max(o.seal, 1.0 - smoothstep(sealW - aa - 0.004, sealW + aa, abs(sd)));
            // the step at its edge
            float2 nrm2 = (abs(q.x) - bx.x > abs(q.y) - bx.y) ? float2(sign(q.x), 0.0) : float2(0.0, sign(q.y));
            float2 wn = nrm2.x * d.dir + nrm2.y * float2(-d.dir.y, d.dir.x);
            float bump = exp(-sd * sd / 0.00016) * saturate(1.0 - w.foot * 60.0);
            o.slope -= wn * (d.p.w / 0.022) * bump;
        }
        else
        {
            float rr = length(q / d.ext) + (w.n0.y - 0.5) * 0.7 + (w.n1.x - 0.5) * 0.35;
            o.craze = max(o.craze, (1.0 - smoothstep(0.55, 0.80, rr)) * d.p.x);
        }
    }
    return o;
}

// --------------------------------------------------------- decals on top ----
float3 paintColour(float id)
{
    if (id < 0.5) return float3(0.50, 0.49, 0.455);
    if (id < 1.5) return float3(0.56, 0.315, 0.045);
    if (id < 2.5) return float3(0.30, 0.028, 0.020);
    if (id < 3.5) return float3(0.62, 0.17, 0.02);
    if (id < 4.5) return float3(0.05, 0.16, 0.42);
    return float3(0.60, 0.07, 0.22);
}

void sampleCover(int layer, float2 uv, float2 du, float2 dv, out Ground o)
{
    float4 a = gTileA.SampleGrad(gWrapS, float3(uv, layer), du, dv);
    float2 n = gTileN.SampleGrad(gWrapS, float3(uv, layer), du, dv).rg * 2.0 - 1.0;
    float2 ro = gTileM.SampleGrad(gWrapS, float3(uv, layer), du, dv).rg;
    o.c = a.rgb; o.r = ro.r; o.ao = ro.g;
    o.m = gTileK.SampleGrad(gWrapS, float3(uv, layer), du, dv).r;
    o.g = -n / sqrt(max(1.0 - dot(n, n), 0.12));
    o.h = a.a * gTile[layer].y + gTile[layer].z;
    o.pool = 0.0; o.porous = 0.35;
}

// Slopes live in world xz here; the caller turns them into its tangent frame.
void walkDecals(inout Walk w, inout Ground s, inout float2 worldSlope, inout float raise, float polish)
{
    [loop] for (; w.at < w.count; ++w.at)
    {
        Decal d = loadDecal(w.first + w.at);
        if ((((d.kind >> 8) & w.bit) == 0u)) continue;
        uint kind = d.kind & 255u;
        float2 ax = d.dir, ay = float2(-d.dir.y, d.dir.x);
        float2 pp = w.p;
        if (kind == K_CRACK || kind == K_TAR) pp += w.warp;
        float2 rel = pp - d.pos;
        float2 q = float2(dot(rel, ax), dot(rel, ay));
        if (abs(q.x) > d.ext.x || abs(q.y) > d.ext.y) continue;

        if (kind == K_CRACK)
        {
            float along = max(abs(q.x) - d.p.w, 0.0);
            float dist = sqrt(along * along + q.y * q.y);
            float wd = d.p.x * (0.45 + 1.3 * w.n1.z);
            float vis = saturate(wd * 2.2 / max(w.foot, 1e-4));
            float aa = max(w.foot * 0.7, 0.0006);
            float cr = (1.0 - smoothstep(wd * 0.5, wd + aa, dist)) * vis;
            float ragged = saturate(1.0 - dist / (wd * 5.0 + 0.004)) * smoothstep(0.45, 0.75, w.n2.x) * vis;
            float3 dirt = lerp(float3(0.010, 0.009, 0.008), float3(0.085, 0.072, 0.058), smoothstep(0.45, 0.7, w.n1.y) * (1.0 - d.p.z * 0.6));
            s.c = lerp(s.c, dirt, cr * (0.55 + 0.40 * d.p.z));
            s.c *= 1.0 - 0.30 * ragged;
            s.r = lerp(s.r, 0.96, cr);
            s.ao *= 1.0 - 0.60 * cr - 0.15 * ragged;
            float near = saturate(1.0 - w.foot * 120.0);
            worldSlope += ay * sign(q.y) * (saturate(1.0 - dist / (wd * 1.6)) * 1.1 + ragged * 0.35) * near;
            s.h -= d.p.y * cr;
        }
        else if (kind == K_TAR)
        {
            float along = max(abs(q.x) - d.p.w, 0.0);
            float dist = sqrt(along * along + q.y * q.y);
            float wd = d.p.x * (0.62 + 0.75 * w.n1.x) + (w.n2.y - 0.5) * 0.008;
            float aa = max(w.foot * 0.7, 0.002);
            float t = 1.0 - smoothstep(wd - aa, wd + aa, dist);
            // tracked thin where wheels run over it
            t *= 1.0 - 0.75 * polish * smoothstep(0.42, 0.70, w.n2.z * 0.6 + w.n1.w * 0.4);
            float3 tar = float3(0.0165, 0.0165, 0.0175) * (0.8 + 0.6 * w.n2.x) + 0.006 * smoothstep(0.5, 0.8, w.n1.y);
            s.c = lerp(s.c, tar, t * 0.95);
            s.r = lerp(s.r, 0.40 + 0.22 * w.n1.z, t);
            s.ao = lerp(s.ao, 1.0, t * 0.7);
            s.g *= 1.0 - 0.72 * t;
            raise += t * 0.0022 * saturate((wd - dist) / 0.015 + 0.2);
            s.h = lerp(s.h, 0.0015, t);
            s.porous = lerp(s.porous, 0.15, t);
        }
        else if (kind == K_COVER)
        {
            float r = length(q), R = d.p.y;
            float aa = max(w.foot, 0.002);
            if (d.p.z > 0.0)
            {
                float cd = r - d.p.z * (1.0 + 0.04 * (w.n1.x - 0.5));
                float ring = (1.0 - smoothstep(-aa, aa, cd)) * smoothstep(R - 0.01, R, r);
                s.c *= lerp(1.0, 0.72 + 0.15 * w.n1.y, ring * 0.85);
                float seam = 1.0 - smoothstep(0.003, 0.008 + aa, abs(cd));
                s.c *= 1.0 - 0.45 * seam * smoothstep(0.35, 0.6, w.n1.z);
            }
            float in0 = 1.0 - smoothstep(R - aa, R + aa, r);
            if (in0 > 0.001)
            {
                float inv = 1.0 / d.p.w;
                float2 uv = float2(q.x, -q.y) * inv + 0.5;
                float2 du = float2(dot(w.ddxP, ax), -dot(w.ddxP, ay)) * inv, dv = float2(dot(w.ddyP, ax), -dot(w.ddyP, ay)) * inv;
                Ground c; sampleCover((int)d.p.x, uv, du, dv, c);
                float2 ws = c.g.x * ax - c.g.y * ay;
                c.c *= 0.85 + 0.35 * w.n0.z;
                s = mixGround(s, c, in0);
                s.g *= 1.0 - in0;
                worldSlope = lerp(worldSlope, ws, in0);
                raise *= 1.0 - in0;
            }
            // dirt packed against the frame
            float pack = smoothstep(R + 0.05, R, r) * (1.0 - in0) * smoothstep(0.35, 0.7, w.n1.w);
            s.c = lerp(s.c, float3(0.045, 0.038, 0.030), pack * 0.5);
        }
        else if (kind == K_PLATE)
        {
            float aa = max(w.foot, 0.0025);
            float sd; float2 uv; float2 scale;
            int layer = (int)d.p.x;
            if (d.p.y >= 9.5)
            {
                float qid = d.p.y - 10.0;
                sd = d.p.w < 0.0 ? length(q) - d.p.z : sdBox2(q, d.p.zw);
                float2 cell = float2(fmod(qid, 2.0), floor(qid * 0.5 + 0.01));
                scale = float2(1.0, -1.0) / 0.64;
                uv = (cell + 0.5) * 0.5 + q * scale;
            }
            else
            {
                sd = sdBox2(q, d.ext - 0.002);
                scale = float2(d.p.y, -d.p.z) * 0.5 / d.ext;
                uv = q * scale + 0.5 * d.p.yz;
            }
            float in0 = 1.0 - smoothstep(-aa, aa, sd);
            if (in0 > 0.001)
            {
                float2 du = float2(dot(w.ddxP, ax), dot(w.ddxP, ay)) * scale, dv = float2(dot(w.ddyP, ax), dot(w.ddyP, ay)) * scale;
                Ground c; sampleCover(layer, uv, du, dv, c);
                float2 ws = c.g.x * ax * sign(scale.x) + c.g.y * ay * sign(scale.y);
                if (d.p.y < 9.5 && d.p.w > 0.0)      // an iron frame round it
                {
                    float fr = smoothstep(-d.p.w - aa, -d.p.w + aa, sd);
                    c.c = lerp(c.c, float3(0.075, 0.066, 0.058) * (0.7 + 0.7 * w.n1.x), fr);
                    c.m = lerp(c.m, 0.75, fr); c.r = lerp(c.r, 0.50 + 0.2 * w.n1.y, fr); c.ao = lerp(c.ao, 1.0, fr);
                    ws *= 1.0 - fr; c.h = lerp(c.h, 0.0, fr);
                }
                c.c *= 0.82 + 0.36 * w.n0.z;
                if (layer == 15) { c.porous = 1.0; }
                s = mixGround(s, c, in0);
                s.g *= 1.0 - in0;
                worldSlope = lerp(worldSlope, ws, in0);
                raise *= 1.0 - in0;
            }
            float lip = saturate(1.0 - abs(sd) / 0.012) * (1.0 - in0);
            s.c *= 1.0 - 0.45 * lip; s.ao *= 1.0 - 0.35 * lip;
        }
        else if (kind == K_PAINT || kind == K_SYMBOL)
        {
            float aa = max(w.foot * 0.75, 0.0015);
            float sd, spray = 0.0; float colour;
            if (kind == K_PAINT)
            {
                float2 wob = (w.n2.zw - 0.5) * 0.004 + (w.n1.xy - 0.5) * 0.006;
                sd = sdBox2(q + wob, max(d.ext - 0.010, 0.01)) - 0.004;
                colour = d.p.x;
            }
            else
            {
                float2 e = q / d.ext;
                float2 uv = float2((e.x * d.p.z * 0.5 + 0.5 + d.p.x) / 8.0, 0.5 - e.y * 0.5);
                float2 su = float2(d.p.z / (16.0 * d.ext.x), -0.5 / d.ext.y);
                float2 du = float2(dot(w.ddxP, ax), dot(w.ddxP, ay)) * su, dv = float2(dot(w.ddyP, ax), dot(w.ddyP, ay)) * su;
                sd = (0.5 - gSymbols.SampleGrad(gClampS, uv, du, dv).r) * 0.16 * (d.ext.x / 0.64);
                sd += (w.n2.z - 0.5) * 0.005;
                colour = d.p.w;
                spray = d.p.w > 2.5 ? 1.0 : 0.0;
            }
            float cover = 1.0 - smoothstep(-aa, aa, sd);
            if (cover > 0.001)
            {
                // Wear: big bald areas, chips, and the crowns of the stones first.
                float crown = saturate(s.h * 900.0 + 0.5);
                float age = saturate(d.p.y + polish * 0.30 - 0.05);
                float bald = w.n0.x * 0.46 + w.n0.w * 0.18 + w.n1.x * 0.24 + w.n2.y * 0.12;
                float keep = smoothstep(age * 0.62 - 0.05, age * 0.62 + 0.10, bald + 0.10 - crown * (0.06 + 0.16 * age) + 0.05 * saturate(-sd * 30.0));
                float flake = smoothstep(0.40, 0.46, w.n1.w * 0.6 + w.n2.x * 0.4 + 0.22 - age * 0.30);
                float a = cover * keep * lerp(1.0, flake, saturate(age * 1.1));
                if (spray > 0.5)
                {
                    a = (1.0 - smoothstep(-0.01, 0.020, sd + (w.n2.x - 0.5) * 0.03)) * (0.85 - 0.6 * d.p.y) * smoothstep(0.15, 0.55, w.n2.w + w.n1.y * 0.4);
                }
                float3 pc = paintColour(colour);
                pc *= 0.86 + 0.22 * w.n1.y;
                // grey with rubber and dust, greyer where wheels run
                float grime = saturate(0.20 + 0.45 * age + 0.35 * polish) * smoothstep(0.25, 0.75, w.n0.z * 0.55 + w.n1.z * 0.45);
                pc = lerp(pc, pc * float3(0.40, 0.385, 0.365) + 0.012, grime);
                s.c = lerp(s.c, pc, a);
                s.r = lerp(s.r, 0.58 + 0.14 * w.n1.z + 0.10 * grime, a);
                s.m *= 1.0 - a;
                s.ao = lerp(s.ao, 1.0, a * 0.6);
                if (spray < 0.5)
                {
                    s.g *= 1.0 - 0.55 * a;
                    raise += a * 0.0016;
                    s.porous = lerp(s.porous, 0.45, a);
                }
            }
        }
        else if (kind == K_SKID)
        {
            float edge = 1.0 - smoothstep(d.p.y * 0.72, d.p.y, abs(q.y) + (w.n2.x - 0.5) * 0.02);
            float ends = d.p.z > 0.5 ? 1.0 : smoothstep(1.0, 0.65, abs(q.x) / d.ext.x);
            float tread = 0.72 + 0.28 * smoothstep(0.2, 0.5, abs(frac(q.y * 38.0) - 0.5));
            float a = edge * ends * tread * d.p.x * (0.45 + 0.75 * w.n1.x) * smoothstep(-0.0010, 0.0006, s.h);
            s.c = lerp(s.c, float3(0.012, 0.012, 0.0125), saturate(a) * 0.80);
            s.r = lerp(s.r, 0.62, saturate(a) * 0.6);
        }
        else
        {
            float rr = length(q / d.ext) + (w.n1.x - 0.5) * 0.55 + (w.n0.w - 0.5) * 0.25;
            float a = (1.0 - smoothstep(0.35, 0.85, rr)) * d.p.x;
            if (a > 0.002)
            {
                float t = d.p.y;
                if (t < 0.5)       // oil
                {
                    s.c *= 1.0 - 0.72 * a * (0.7 + 0.5 * w.n2.x);
                    s.r = lerp(s.r, 0.42, a * 0.75);
                    s.porous = lerp(s.porous, 0.1, a);
                }
                else if (t < 1.5)  // silt
                {
                    float m = a * smoothstep(0.30, 0.65, w.n1.y * 0.6 + w.n2.z * 0.5);
                    s.c = lerp(s.c, float3(0.050, 0.041, 0.031) * (0.7 + 0.7 * w.n2.x), m * 0.8);
                    s.r = lerp(s.r, 0.95, m); s.g *= 1.0 - 0.5 * m;
                }
                else if (t < 2.5)  // something spilled and dried
                {
                    float rim = smoothstep(0.50, 0.64, rr) * (1.0 - smoothstep(0.64, 0.80, rr));
                    s.c *= 1.0 - (0.34 * a + 0.22 * rim * d.p.x) * (0.75 + 0.4 * w.n2.y);
                    s.r -= 0.06 * a;
                }
                else if (t < 3.5) s.c = lerp(s.c, s.c * float3(1.05, 0.66, 0.40), a * 0.55);   // rust
                else { float m = a * smoothstep(0.42, 0.60, w.n2.x * 0.5 + w.n1.z * 0.6); s.c = lerp(s.c, float3(0.46, 0.445, 0.42), m * 0.55); }
            }
        }
    }
}

// ------------------------------------------------------------- base ground ---
Ground asphaltGround(float2 uv, float2 dx, float2 dy, PatchInfo pi, float polish, float oil, Walk w)
{
    float age = saturate(pi.age + (w.n0.w - 0.5) * 0.30 + (w.n1.w - 0.5) * 0.10);
    float2 off = pi.off;
    float4 slow = float4(w.n0.x, w.n0.y, 0, 0);
    Ground g;
    float t = age * 2.0;
    if (t < 1.0) g = mixGround(tileLayer(L_FRESH, uv, dx, dy, off, slow), tileLayer(L_WORN, uv, dx, dy, off, slow), smoothstep(0.2, 0.8, t));
    else         g = mixGround(tileLayer(L_WORN, uv, dx, dy, off, slow), tileLayer(L_OLD, uv, dx, dy, off, slow), smoothstep(0.2, 0.8, t - 1.0));
    if (pi.craze > 0.01)
    {
        Ground cz = tileLayer(L_CRAZE, uv, dx, dy, off * 0.5, slow);
        g = mixGround(g, cz, smoothstep(0.15, 0.55, pi.craze + (w.n1.x - 0.5) * 0.3));
    }
    g.c *= pi.tone;

    // Macro: no street is one grey. Long soft patches, then blotches.
    float macro = (w.n0.z - 0.5) * 0.30 + (w.n0.x - 0.5) * 0.16 + (w.n1.y - 0.5) * 0.10;
    g.c *= 1.0 + macro;
    g.c = lerp(g.c, g.c * float3(1.06, 1.0, 0.93), saturate(w.n0.y * 1.6 - 0.55) * 0.55 * age);

    // Tyres polish the crowns and leave rubber; the strip between them drips.
    g.g *= 1.0 - 0.40 * polish;
    g.r -= 0.13 * polish * (0.6 + 0.6 * w.n1.z);
    float3 rubber = lerp(g.c * 0.80, g.c * 0.94 + 0.006, saturate(1.0 - age * 1.4));
    g.c = lerp(g.c, rubber, polish * (0.55 + 0.5 * w.n0.w));
    float drip = oil * (0.45 + 0.8 * smoothstep(0.35, 0.75, w.n1.x * 0.6 + w.n0.y * 0.5));
    g.c *= 1.0 - 0.42 * saturate(drip);
    g.r -= 0.12 * saturate(drip);
    // dust settles where nothing drives
    float dust = (1.0 - polish) * (1.0 - oil) * smoothstep(0.35, 0.8, w.n0.z * 0.5 + w.n1.w * 0.5) * (0.35 + 0.5 * age);
    g.c = lerp(g.c, float3(0.155, 0.140, 0.118), dust * 0.16 * saturate(1.0 - g.h * 700.0));

    if (pi.seal > 0.0)
    {
        g.c = lerp(g.c, float3(0.0175, 0.0175, 0.0185) * (0.8 + 0.6 * w.n2.x), pi.seal * 0.94);
        g.r = lerp(g.r, 0.44 + 0.2 * w.n1.z, pi.seal);
        g.g *= 1.0 - 0.7 * pi.seal;
        g.porous = lerp(g.porous, 0.2, pi.seal);
    }
    else g.c *= 1.0 - 0.40 * pi.edge * smoothstep(0.3, 0.6, w.n1.y);
    g.h += pi.h * 0.2;
    return g;
}

// Joint between two slabs: distance in metres to it, and what it looks like.
void cutJoint(inout Ground g, inout float2 tslope, float dist, float2 dirn, float halfW, float depth, float foot, float dirt)
{
    float aa = max(foot * 0.8, 0.0010);
    float vis = saturate(halfW * 2.5 / max(foot, 1e-4));
    float j = (1.0 - smoothstep(halfW * 0.55, halfW + aa, dist)) * vis;
    float arris = saturate(1.0 - dist / (halfW * 2.6)) * vis;
    g.c = lerp(g.c, lerp(float3(0.030, 0.027, 0.023), float3(0.085, 0.074, 0.060), dirt), j * 0.86);
    g.c *= 1.0 - 0.10 * arris;
    g.r = lerp(g.r, 0.95, j);
    g.ao *= 1.0 - 0.50 * j - 0.10 * arris;
    tslope += dirn * (depth / (halfW * 1.8)) * arris * saturate(1.0 - foot * 90.0);
    g.h -= depth * j;
}

Ground walkGround(RoadOut i, float2 uv, float2 dx, float2 dy, Walk w, PatchInfo pi, inout float2 tslope)
{
    float style = (float)i.mat.y;
    float seed = (float)i.mat.z * 0.731;
    float4 slow = float4(w.n0.x, w.n0.y, 0, 0);
    float2 off = float2(frac(seed * 3.3), frac(seed * 5.9));
    Ground g;

    if (style < 0.5)
    {
        float2 sl = i.slab.xy;
        float2 id = floor(sl);
        float2 f = sl - id;
        float h0 = hash21(id + seed * 13.1), h1 = hash21(id + seed * 7.7 + 31.0), h2 = hash21(id + seed * 3.1 + 77.0);
        // Not every flag was poured the same year.
        float worn = saturate(h0 * 1.15 - 0.12 + (w.n0.w - 0.5) * 0.4);
        float2 soff = off + float2(h1, h2) * 3.0;
        Ground a = tileLayer(L_CONC, uv, dx, dy, soff, slow), b = tileLayer(L_CONCW, uv, dx, dy, soff, slow);
        g = mixGround(a, b, smoothstep(0.25, 0.75, worn));
        g.c *= 0.80 + 0.32 * h2;
        g.c = lerp(g.c, g.c * float3(1.05, 1.0, 0.93), h1);
        // tooled smooth border, then the joint
        float2 m = min(f, 1.0 - f) * 1.5;
        float dEdge = min(m.x, m.y);
        float border = 1.0 - smoothstep(0.045, 0.052, dEdge + (w.n2.x - 0.5) * 0.004);
        g.g *= 1.0 - 0.55 * border; g.c *= 1.0 + 0.05 * border; g.r -= 0.05 * border;
        float2 tilt = (float2(h1, h2) - 0.5) * 0.016;
        tslope += tilt;
        if (m.x < m.y) cutJoint(g, tslope, m.x, float2(f.x < 0.5 ? 1.0 : -1.0, 0.0), 0.0045, 0.007, w.foot, w.n1.x);
        else           cutJoint(g, tslope, m.y, float2(0.0, f.y < 0.5 ? 1.0 : -1.0), 0.0045, 0.007, w.foot, w.n1.x);
        // a broken corner now and then
        if (h0 > 0.86)
        {
            float2 c = float2(h1 > 0.5 ? f.x : 1.0 - f.x, h2 > 0.5 ? f.y : 1.0 - f.y) * 1.5;
            float dd = abs(c.x * 0.8 + c.y - (0.35 + 0.5 * h2) + (w.n1.z - 0.5) * 0.10 + (w.n2.y - 0.5) * 0.02);
            float cr = 1.0 - smoothstep(0.0008, 0.0026 + w.foot, dd);
            g.c *= 1.0 - 0.65 * cr; g.ao *= 1.0 - 0.4 * cr; g.r = lerp(g.r, 0.95, cr); g.h -= 0.004 * cr;
        }
    }
    else if (style < 1.5)
    {
        // Bluestone: courses of different width, stones of different length.
        float2 pos = i.slab.xy * 1.5;
        float row = floor(pos.y / 1.15 + 0.0001);
        float rh = hash11(row * 7.3 + seed);
        float len = 1.35 + 1.1 * rh;
        float sx = pos.x / len + rh * 5.0;
        float2 id = float2(floor(sx), row);
        float2 f = float2(frac(sx) * len, frac(pos.y / 1.15) * 1.15);
        float h0 = hash21(id + seed * 11.3), h1 = hash21(id + seed * 5.7 + 9.0), h2 = hash21(id + 41.0);
        g = tileLayer(L_BLUE, uv, dx, dy, off + float2(h1, h2) * 3.0, slow);
        g.c *= 0.74 + 0.46 * h0;
        g.c = lerp(g.c, g.c * float3(1.14, 1.0, 0.86), smoothstep(0.55, 1.0, h1) * 0.7);
        tslope += (float2(h1, h2) - 0.5) * 0.020;
        float2 m = float2(min(f.x, len - f.x), min(f.y, 1.15 - f.y)) + (w.n1.xy - 0.5) * 0.012;
        if (m.x < m.y) cutJoint(g, tslope, abs(m.x), float2(f.x < len * 0.5 ? 1.0 : -1.0, 0.0), 0.0055, 0.008, w.foot, w.n1.z);
        else           cutJoint(g, tslope, abs(m.y), float2(0.0, f.y < 0.57 ? 1.0 : -1.0), 0.0055, 0.008, w.foot, w.n1.z);
    }
    else
    {
        // Hexagonal block, 0.21 m across the flats.
        float2 pos = i.slab.xy * 1.5 / 0.21;
        const float2 hx = float2(1.0, 1.7320508);
        float2 a = fmod(pos + 400.0 * hx, hx) - hx * 0.5, b = fmod(pos + 400.0 * hx + hx * 0.5, hx) - hx * 0.5;
        float2 gv = dot(a, a) < dot(b, b) ? a : b;
        float2 id = floor((pos - gv) * 2.0 + 0.5);
        float2 ag = abs(gv);
        float dotH = dot(ag, normalize(float2(1.0, 1.7320508)));
        float edge = (0.5 - max(ag.x, dotH)) * 0.21;
        float2 dirn = ag.x > dotH ? float2(-sign(gv.x), 0.0) : -sign(gv) * float2(0.5, 0.8660254);
        float h0 = hash21(id + seed), h1 = hash21(id * 1.7 + 3.0), h2 = hash21(id * 0.7 + 23.0);
        g = tileLayer(L_WORN, uv, dx, dy, off + float2(h1, h2), slow);
        Ground gf = tileLayer(L_CONCW, uv, dx, dy, off + float2(h2, h1), slow);
        g = mixGround(g, gf, 0.28);
        g.c *= 0.62 + 0.46 * h0;
        g.c = lerp(g.c, g.c * float3(1.10, 1.0, 0.90), h1 * 0.5);
        g.g *= 0.7;
        tslope += (float2(h1, h2) - 0.5) * 0.045;
        float chip = (w.n2.x - 0.5) * 0.004;
        cutJoint(g, tslope, max(edge + chip, 0.0), dirn, 0.0040, 0.008, w.foot, w.n1.x);
        g.c = lerp(g.c, float3(0.060, 0.070, 0.028), (1.0 - smoothstep(0.004, 0.012, edge)) * smoothstep(0.60, 0.80, w.n0.y) * 0.6);
    }

    // The walked middle is cleaner; the kerb side and the wall side are not.
    float d = i.uvsd.w;
    float lane = smoothstep(0.35, 1.0, d) * (1.0 - smoothstep(2.6, 4.2, d));
    float grime = saturate((1.0 - lane) * 0.75 + (w.n0.x - 0.45) * 0.9) * smoothstep(0.2, 0.8, w.n0.z * 0.6 + w.n1.x * 0.4);
    g.c *= 1.0 - 0.36 * grime;
    g.c *= 1.0 + (w.n0.y - 0.5) * 0.22 + (w.n1.w - 0.5) * 0.08;
    g.r -= 0.05 * lane;

    // Gum: black, flat, everywhere people stand.
    float2 gp = w.p * 4.2;
    float2 gid = floor(gp);
    float gh = hash21(gid + 3.7);
    if (gh < 0.20 && style < 1.5)
    {
        float2 ctr = gid + 0.3 + 0.4 * hash22(gid + 11.0);
        float rad = (0.011 + 0.012 * hash21(gid + 5.0)) * 4.2;
        float rr = length((gp - ctr) + (w.n2.xy - 0.5) * 0.035);
        float gum = 1.0 - smoothstep(rad * 0.80, rad * 1.05 + w.foot * 3.0, rr);
        float fresh = step(0.94, hash21(gid + 8.0));
        g.c = lerp(g.c, lerp(float3(0.030, 0.029, 0.028), float3(0.30, 0.235, 0.235), fresh), gum * 0.85);
        g.r = lerp(g.r, 0.62, gum); g.g *= 1.0 - 0.8 * gum;
    }

    if (pi.walk > 0.01)          // somebody's trench, made good in asphalt
    {
        PatchInfo q = pi; q.seal = 0.0; q.craze = 0.0;
        Ground as = asphaltGround(uv, dx, dy, q, 0.0, 0.0, w);
        g = mixGround(g, as, pi.walk);
        tslope *= 1.0 - pi.walk;
    }
    return g;
}

Ground kerbGround(RoadOut i, float2 uv, float2 dx, float2 dy, Walk w, inout float2 tslope, float3 Ngeo)
{
    float seed = (float)i.mat.z * 0.731;
    bool corner = (i.mat.w & 1u) != 0u;
    float s = i.uvsd.z, v = i.uvsd.y;
    // stones between 1.4 and 2.2 m
    float k = s / 1.8 + seed * 3.0;
    float id = floor(k), f = frac(k);
    float jit = (hash11(id + seed) - 0.5) * 0.22, jit2 = (hash11(id + 1.0 + seed) - 0.5) * 0.22;
    float dj = min(abs(f - jit * 0.0) , abs(1.0 - f)) * 1.8;
    float h0 = hash11(id * 3.7 + seed), h1 = hash11(id * 1.9 + seed + 4.0);
    float4 slow = float4(w.n0.x, w.n0.y, 0, 0);
    Ground g = tileLayer(L_GRAN, uv, dx, dy, float2(h0, h1) * 3.0, slow);
    g.c *= 0.72 + 0.40 * h0;
    g.c = lerp(g.c, g.c * float3(1.10, 0.99, 0.90), h1 * 0.6);
    tslope += (float2(h1, h0) - 0.5) * 0.02;

    float top = saturate(Ngeo.y * 1.6 - 0.5);
    float nose = saturate(1.0 - abs(Ngeo.y - 0.72) * 2.6);
    if (corner)     // steel-faced corner
    {
        float steel = smoothstep(0.15, 0.10, i.uvsd.w - 0.05) ;
        float3 sc = float3(0.085, 0.076, 0.068) * (0.75 + 0.5 * w.n1.x);
        float rust = smoothstep(0.40, 0.75, w.n0.z * 0.4 + w.n1.y * 0.6);
        sc = lerp(sc, float3(0.095, 0.048, 0.026), rust * 0.75);
        g.c = lerp(g.c, sc, steel); g.m = lerp(g.m, 0.85 - 0.6 * rust, steel); g.r = lerp(g.r, 0.42 + 0.35 * rust, steel); g.g *= 1.0 - 0.75 * steel;
        float scrape = nose * smoothstep(0.35, 0.7, w.n1.w);
        g.c = lerp(g.c, float3(0.30, 0.29, 0.28), scrape * steel * 0.7); g.r = lerp(g.r, 0.30, scrape * steel);
    }
    else
    {
        // chipped arris
        float chip = nose * smoothstep(0.50, 0.66, w.n1.x * 0.62 + w.n2.y * 0.38 + (h1 - 0.5) * 0.18);
        g.c = lerp(g.c, float3(0.36, 0.345, 0.325) * (0.7 + 0.5 * w.n2.x), chip * 0.6);
        tslope += (w.n2.xy - 0.5) * 2.2 * chip;
        g.ao *= 1.0 - 0.25 * chip;
        float aa = max(w.foot, 0.0012);
        float j = (1.0 - smoothstep(0.0032, 0.0058 + aa, dj)) * saturate(0.012 / max(w.foot, 1e-4));
        g.c = lerp(g.c, float3(0.040, 0.034, 0.028), j * 0.85); g.ao *= 1.0 - 0.45 * j; g.r = lerp(g.r, 0.95, j);
        tslope.x += (f > 0.5 ? -1.0 : 1.0) * saturate(1.0 - dj / 0.012) * 0.8 * saturate(1.0 - w.foot * 90.0);
    }
    // tyres and splash on the face
    float face = 1.0 - top;
    float splash = face * (0.35 + 0.65 * saturate(1.0 - v / 0.10)) * smoothstep(0.15, 0.75, w.n0.w * 0.5 + w.n1.z * 0.5);
    g.c = lerp(g.c, float3(0.042, 0.036, 0.030), splash * 0.62);
    float scuff = face * smoothstep(0.56, 0.72, w.n0.y * 0.7 + w.n1.y * 0.3) * smoothstep(0.02, 0.06, v);
    g.c = lerp(g.c, float3(0.014, 0.014, 0.014), scuff * 0.55); g.r = lerp(g.r, 0.60, scuff * 0.5);
    g.c *= 1.0 - top * 0.22 * smoothstep(0.35, 0.7, w.n0.x);
    g.ao *= lerp(1.0, 0.55 + 0.45 * saturate(v / 0.05), face);
    return g;
}

// ---------------------------------------------------------------- weather ----
float roadPool(Walk w, float polish, float hold, float sdy, uint mat, float ramp)
{
    // Where water stands: shallow pans metres across, the ruts, the gutter.
    float pan = w.n0.y * 0.62 + w.n0.x * 0.30 + w.n1.w * 0.08;
    float p = (pan - 0.5) * 2.1;
    if (mat == MAT_ASPHALT) p += polish * 0.20 - 0.06;
    if (mat == MAT_GUTTER)  p += smoothstep(-0.62, -0.05, sdy) * 1.25 * (1.0 - 0.75 * ramp) - 0.10;
    if (mat == MAT_WALK)    p -= 0.30;
    if (mat == MAT_KERB)    p -= 1.2;
    return p + hold;
}

void roadSnow(inout float3 baseColor, inout float roughness, inout float metallic, inout float3 N, float3 worldPos)
{
    float cover = saturate(gWet.y);
    if (cover <= 0.001) return;
    float up = saturate(N.y);
    float T = gAtmos.y;
    float falling = saturate(gAtmos.w);
    float wet = saturate((T + 1.5) / 5.0);
    float n0 = gNoise.Sample(gWrapS, worldPos.xz * 0.31).r, n1 = gNoise.Sample(gWrapS, worldPos.xz * 0.047 + 0.3).g;
    float n = n0 * 0.65 + n1 * 0.35;
    float slopeHold = smoothstep(lerp(0.18, 0.32, wet), lerp(0.52, 0.70, wet), up);
    float patch = smoothstep(0.08, 0.78, cover * 1.25 - n * (0.55 - cover * 0.35));
    float snow = saturate(cover * slopeHold * patch);
    float3 dryCol = float3(0.93, 0.95, 0.99), wetCol = float3(0.72, 0.76, 0.82), slush = float3(0.58, 0.62, 0.66);
    float3 scol = lerp(dryCol, lerp(wetCol, slush, saturate(gWet.x * 0.8)), wet);
    scol = lerp(scol, dryCol, falling * (1.0 - wet) * 0.35);
    baseColor = lerp(baseColor, scol, snow);
    roughness = lerp(roughness, lerp(0.88, 0.22, wet), snow);
    metallic = lerp(metallic, 0.0, snow);
}

// Returns how much of the pixel is standing water.
float roadWet(inout float3 c, inout float r, inout float m, inout float ao, inout float3 N, float3 Ng,
              float3 wpos, float h, float pool, float porous, float foot)
{
    float wet = saturate(gWet.x);
    float field = streetWaterWeight(wpos);
    float mm = field > 0.0 ? streetWater(wpos.xz).x : 0.0;
    if (wet < 0.01 && mm < 0.05) return 0.0;
    float up = saturate(Ng.y);
    // The film: pores fill first and go dark, then the crowns shine.
    float damp = saturate(wet * 1.7) * lerp(0.35, 1.0, up);
    c *= lerp(1.0, lerp(0.86, 0.50, porous), damp);
    float film = saturate(wet * 1.25 - 0.12) * lerp(0.35, 1.0, up);
    float low = saturate(0.5 - h * 380.0);
    // The film was made this rough for a mirror that knows no roughness. A traced
    // one does, and real water on stones is a good deal smoother.
    const float2 sheen = rtOn(RT_MIRROR) ? float2(0.13, 0.05) : float2(0.30, 0.13);
    r = lerp(r, lerp(sheen.x, sheen.y, low), film * (rtOn(RT_MIRROR) ? 0.985 : 0.92));
    N = normalize(lerp(N, Ng, film * (0.25 + 0.45 * low)));

    float level = saturate((wet - 0.25) / 0.75);
    float stand = level * 1.75 - 1.0 + pool * 0.62;
    // relief breaks the shore line: water in the hollows, stones standing clear
    float water = smoothstep(0.0, 0.16, stand - clamp(h * 120.0, -0.12, 0.16));
    // Near the camera the real depth, against the relief of the stones in mm.
    water = lerp(water, smoothstep(0.0, 1.5, mm - 0.9 - clamp(h * 1000.0, -1.2, 2.5)), field);
    water *= smoothstep(0.80, 0.97, up);
    if (water > 0.001)
    {
        c *= lerp(1.0, 0.55 * lerp(1.0, 0.45 + 0.55 * exp(-mm * 0.06), field), water);
        r = lerp(r, 0.035, water);
        m *= 1.0 - water;
        ao = lerp(ao, 1.0, water * 0.8);
        float3 flatN = float3(0, 1, 0);
        float rain = saturate(gAtmos.z) * saturate(1.0 - foot * 25.0);
        if (rain > 0.002)
        {
            float2 grad = 0.0;
            [unroll] for (int k = 0; k < 3; ++k)
            {
                float scale = 2.3 + (float)k * 1.15;
                float2 cp = wpos.xz * scale + float2((float)k * 3.1, (float)k * 1.7);
                float2 cell = floor(cp);
                float hh = hash21(cell + float2((float)k * 7.0, 2.3));
                float phase = frac(gCamPos.w * (1.15 + 0.22 * (float)k) + hh);
                float2 ctr = 0.25 + 0.5 * hash22(cell + floor(gCamPos.w * (1.15 + 0.22 * (float)k) + hh));
                float2 fp = frac(cp) - ctr;
                float d = length(fp) + 1e-4;
                float ring = sin((d - phase * 0.55) * 46.0) * exp(-abs(d - phase * 0.55) * 14.0) * (1.0 - phase) * saturate(1.0 - d * 2.2);
                grad += fp / d * ring;
            }
            flatN = normalize(float3(grad.x * 0.30 * rain, 1.0, grad.y * 0.30 * rain));
        }
        N = normalize(lerp(N, flatN, water));
    }
    return water;
}

// ------------------------------------------------------------ pixel: scene ---
Walk beginWalk(RoadOut i)
{
    Walk w;
    w.p = i.wpos.xz;
    w.ddxP = ddx(w.p); w.ddyP = ddy(w.p);
    w.foot = sqrt(max(length(w.ddxP) * length(w.ddyP), 1e-10));
    w.n0 = gNoise.Sample(gWrapS, w.p * 0.0431 + 0.13);
    w.n1 = gNoise.Sample(gWrapS, w.p * 0.337);
    w.n2 = gNoise.Sample(gWrapS, w.p * 2.77);
    float2 c = floor((w.p - gGrid.xy) * gGrid.z);
    w.first = 0; w.count = 0; w.at = 0;
    if (c.x >= 0.0 && c.y >= 0.0 && c.x < gGridDim.x && c.y < gGridDim.y)
    {
        uint run = gCells.Load(int3((int2)c, 0));
        w.first = run >> 8; w.count = run & 255u;
    }
    w.bit = 1u << i.mat.x;
    w.warp = (w.n1.xy - 0.5) * 0.085 + (w.n2.zw - 0.5) * 0.012;
    return w;
}

float4 PSRoad(RoadOut i) : SV_Target
{
    uint mat = i.mat.x;
    float3 Ng = normalize(i.nrm);
    float3 T = normalize(i.tan - Ng * dot(i.tan, Ng));
    float3 B = -cross(Ng, T);
    float sdy = i.uvsd.w;

    Walk w = beginWalk(i);
    float2 uv = i.uvsd.xy;
    float2 dx = ddx(uv), dy = ddy(uv);

    float4 ctl = gControl.SampleLevel(gClampS, (w.p - gCtl.xy) * gCtl.zw + (w.n1.xy - 0.5) * gCtl.zw * 0.10, 0);
    float polish = (mat == MAT_ASPHALT || mat == MAT_GUTTER) ? ctl.r : 0.0;
    float oil    = (mat == MAT_ASPHALT || mat == MAT_GUTTER) ? ctl.g : 0.0;
    polish = saturate(polish * (0.75 + 0.5 * w.n0.w));

    PatchInfo pi = walkPatches(w, ctl.b);
    Ground s;
    float2 tslope = 0.0, worldSlope = 0.0;
    float raise = 0.0;

    [branch] if (mat == MAT_WALK)      s = walkGround(i, uv, dx, dy, w, pi, tslope);
    else if (mat == MAT_KERB)          s = kerbGround(i, uv, dx, dy, w, tslope, Ng);
    else if (mat == MAT_IRON)
    {
        s.c = float3(0.052, 0.047, 0.042) * (0.7 + 0.7 * w.n1.x); s.r = 0.55 + 0.2 * w.n1.y; s.m = 0.75; s.ao = 1.0; s.g = (w.n2.xy - 0.5) * 0.25; s.h = 0.0; s.pool = 0.0; s.porous = 0.3;
        float rust = smoothstep(0.45, 0.75, w.n1.z * 0.6 + w.n0.w * 0.4);
        s.c = lerp(s.c, float3(0.070, 0.037, 0.020), rust * 0.7); s.m = lerp(s.m, 0.2, rust); s.r = lerp(s.r, 0.88, rust);
        float wearT = saturate(Ng.y) * smoothstep(0.35, 0.6, w.n1.w); s.c = lerp(s.c, float3(0.16, 0.155, 0.15), wearT * 0.5); s.r = lerp(s.r, 0.38, wearT * 0.5);
    }
    else if (mat == MAT_PIT)
    {
        s = tileLayer(L_CONCW, uv, dx, dy, 0.0, float4(w.n0.x, 0, 0, 0)); s.c *= 0.22; s.ao *= 0.5;
        s.ao *= saturate(1.0 + (i.wpos.y + 0.02) * 8.0);
    }
    else
    {
        s = asphaltGround(uv, dx, dy, pi, polish, oil, w);
        if (mat == MAT_GUTTER)
        {
            float t = saturate(1.0 + sdy / 0.75);
            float band = smoothstep(0.15, 0.95, t);
            float gr = band * smoothstep(0.10, 0.75, w.n0.z * 0.45 + w.n1.x * 0.40 + w.n2.y * 0.15 + 0.15 * band);
            s.c = lerp(s.c, float3(0.050, 0.043, 0.035) * (0.7 + 0.7 * w.n1.w), gr * 0.72);
            s.r = lerp(s.r, 0.93, gr * 0.7);
            // grit swept into the corner
            float silt = smoothstep(0.80, 1.0, t + (w.n1.y - 0.5) * 0.16);
            s.c = lerp(s.c, float3(0.095, 0.080, 0.060) * (0.55 + 0.9 * w.n2.x), silt * 0.65);
            s.g = lerp(s.g, (w.n2.xy - 0.5) * 0.9, silt * 0.6);
            s.ao *= 1.0 - 0.50 * smoothstep(0.70, 1.0, t) * (1.0 - i.slab.z);
        }
    }

    worldSlope += pi.slope;
    walkDecals(w, s, worldSlope, raise, polish);

    // Anything that lies ON the surface has an edge; take it from the screen.
    {
        float2 px = w.ddxP, py = w.ddyP;
        float det = px.x * py.y - px.y * py.x;
        float hx = ddx(raise), hy = ddy(raise);
        float k = saturate(1.0 - w.foot * 140.0);
        if (abs(det) > 1e-12 && k > 0.0)
        {
            float2 gr = float2(hx * py.y - hy * px.y, hy * px.x - hx * py.x) / det;
            worldSlope += clamp(gr, -0.8, 0.8) * k;
        }
    }

    float flat01 = saturate(Ng.y * 4.0 - 2.6);
    float2 slope = s.g + tslope + float2(dot(worldSlope, T.xz), dot(worldSlope, B.xz)) * flat01;
    float3 N = normalize(Ng - T * slope.x - B * slope.y);

    float rough = saturate(s.r), metal = s.m, ao = s.ao;
    float3 base = s.c;
    float pool = roadPool(w, polish, pi.hold, sdy, mat, i.slab.z);
    roadWet(base, rough, metal, ao, N, Ng, i.wpos, s.h, pool, s.porous, w.foot);
    roadSnow(base, rough, metal, N, i.wpos);

    float3 c = shadeSurface(N, i.wpos, base, rough, metal, ao, i.clip.xy, 0.0);

    // The kerb is ten centimetres high and the cascades do not know it exists:
    // its shadow in the gutter is worked out on the spot, and taken back out of
    // the sun shadeSurface has just put in.
    if (mat == MAT_GUTTER && gLightDir.y > 0.02)
    {
        float toward = dot(gLightDir.xz, B.xz);
        if (toward > 0.0)
        {
            float climb = i.wpos.y + (-sdy) * gLightDir.y / max(toward, 1e-3);
            float sh = smoothstep(0.006, -0.010, climb - gGridDim.z);
            if (sh > 0.0)
            {
                float2 screen = gScreenAO.Load(int3((int2)i.clip.xy, 0)).rg;
                Surface sf = makeSurface(N, i.wpos, base, rough, metal, ao);
                float ndl = saturate(dot(sf.N, gLightDir.xyz));
                float vis = shadowFactor(i.wpos, sf.N, ndl) * screen.g;
                c -= directLight(sf, gLightDir.xyz, gLightColor.rgb, vis * sh);
                c = max(c, 0.0);
            }
        }
    }
    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}

// --------------------------------------------------------- pixel: prepass ----
// Same packing as prepass.hlsl. Decals are left out on purpose - this buffer only
// decides how a reflection is traced - but standing water is not: it is the whole
// reason a wet street reflects.
float2 octEncodeN(float3 n)
{
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;
}

float4 PSRoadPre(RoadOut i) : SV_Target
{
    float3 Ng = normalize(i.nrm);
    float rough = 0.86, metal = 0.0, ao = 1.0;
    float3 base = 0.2;
    float3 N = Ng;
    if (gWet.x > 0.01 || gPuddle.y > 0.0)
    {
        Walk w = beginWalk(i);
        float4 ctl = gControl.SampleLevel(gClampS, (w.p - gCtl.xy) * gCtl.zw, 0);
        float pool = roadPool(w, ctl.r, 0.0, i.uvsd.w, i.mat.x, i.slab.z);
        roadWet(base, rough, metal, ao, N, Ng, i.wpos, 0.0, pool, 1.0, w.foot);
        N = Ng;
    }
    roadSnow(base, rough, metal, N, i.wpos);
    float depth = dot(i.wpos - gCamPos.xyz, gCamFwd.xyz);
    return float4(octEncodeN(Ng), packRoughMetal(rough, metal), depth);
}
