// =============================================================================
//  rt_scene.hlsli - the world as a ray meets it.
//
//  Descriptor set 3 (HLSL space1), filled by gpu/RayScene.cpp:
//    t0  the top level structure    t1  a record per instance
//    t2  every texture a ray may hit, all as 2D arrays    s0  their sampler
//
//  A hit is a triangle number and two barycentrics; rtSurface() turns that into
//  a colour, a normal and a roughness by reading the very vertices the
//  rasteriser draws. It is a reading of the material, not the material: no
//  relief, no decals, one texture where the eye would get five. In a reflection
//  or in a bounce nobody can tell, and it costs a tenth.
//
//  Ray queries, in full screen fragment passes. Why not a ray tracing pipeline:
//  see docs/render/RAYTRACING.md.
// =============================================================================
#ifndef PM_RT_SCENE_HLSLI
#define PM_RT_SCENE_HLSLI
#include "pbr.hlsli"

struct RtRecord
{
    uint64_t vb, ib, pos;
    uint     format, flags;
    float3   tint;   float emissive;
    float    rough, metal, ao, reflectance;
    uint4    tex;
    float4   uv;
    float4   extra;
};

RaytracingAccelerationStructure gRtScene : register(t0, space1);
StructuredBuffer<RtRecord> gRtRecords : register(t1, space1);
Texture2DArray gRtTex[] : register(t2, space1);
SamplerState gRtSamp : register(s0, space1);

// gpu/RayScene.h
#define RTF_SIMPLE  0
#define RTF_SKIN    1
#define RTF_FACADE  2
#define RTF_PROPS   3
#define RTF_TREE    4
#define RTF_ROAD    5
#define RTF_TERRAIN 6
#define RTG_LEAF    1
#define RTG_CUT     2
#define RTG_COAT    4
#define RTG_POSED   8
#define RTG_TERRAIN 16
#define RTM_WORLD   1
#define RTM_FIXTURE 2
#define RTM_CUT     4
#define RTM_ALL     7
#define RTM_LAMPS   5

#define RT_RAY_FLAGS (RAY_FLAG_CULL_BACK_FACING_TRIANGLES | RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES)

// ------------------------------------------------------------------ memory ---
uint   rtU(uint64_t a)  { return vk::RawBufferLoad<uint>(a, 4); }
uint2  rtU2(uint64_t a) { return vk::RawBufferLoad<uint2>(a, 4); }
uint3  rtU3(uint64_t a) { return vk::RawBufferLoad<uint3>(a, 4); }
float2 rtF2(uint64_t a) { return vk::RawBufferLoad<float2>(a, 4); }
float3 rtF3(uint64_t a) { return vk::RawBufferLoad<float3>(a, 4); }
float4 rtUnorm8(uint v) { return float4(uint4(v, v >> 8, v >> 16, v >> 24) & 255u) / 255.0; }
float3 rtSnorm8(uint v) { return float3((int3)uint3(v << 24, v << 16, v << 8) >> 24) / 127.0; }
float3 rtSnorm10(uint v) { return max(float3((int3)uint3(v << 22, v << 12, v << 2) >> 22) / 511.0, -1.0); }
float3 rtSnorm16(uint2 v) { return float3((int3)uint3(v.x << 16, v.x, v.y << 16) >> 16) / 32767.0; }
float3 rtOct(uint v)
{
    float2 e = float2((int2)uint2(v << 16, v) >> 16) / 32767.0;
    float3 n = float3(e, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return normalize(n);
}

uint rtStride(uint format)
{
    if (format == RTF_SKIN) return 60;
    if (format == RTF_FACADE) return 44;
    if (format == RTF_TREE) return 36;
    if (format == RTF_ROAD) return 52;
    if (format == RTF_SIMPLE || format == RTF_TERRAIN) return 40;      // PackedVertex
    return 48;
}
uint rtUvAt(uint format)
{
    if (format == RTF_SKIN) return 48;
    if (format == RTF_FACADE) return 28;
    if (format == RTF_PROPS) return 24;
    if (format == RTF_SIMPLE || format == RTF_TERRAIN) return 28;
    return 20;
}
float3 rtNormal(RtRecord r, uint64_t v, uint i)
{
    if (r.flags & RTG_POSED) return rtOct(rtU(r.pos + (uint64_t)i * 16 + 12));
    if (r.format == RTF_FACADE) return rtSnorm8(rtU(v + 20));
    if (r.format == RTF_PROPS)  return rtSnorm16(rtU2(v + 12));
    if (r.format == RTF_TREE || r.format == RTF_ROAD) return rtSnorm8(rtU(v + 12));
    if (r.format == RTF_SIMPLE || r.format == RTF_TERRAIN) return rtSnorm10(rtU(v + 12));
    return rtF3(v + 12);
}

float4 rtTexelAt(uint tex, float2 uv, float slice, float lod)
{
    return gRtTex[NonUniformResourceIndex(tex)].SampleLevel(gRtSamp, float3(uv, slice), lod);
}

// `foot` is log2 of the ray's footprint in uv: how many texels that is, only
// the texture knows. `most` keeps an atlas from running its tiles together.
float4 rtTexel(uint tex, float2 uv, float slice, float foot, float most)
{
    uint tw, th, tl, levels;
    gRtTex[NonUniformResourceIndex(tex)].GetDimensions(0, tw, th, tl, levels);
    const float lod = min(foot + log2((float)max(tw, th)), most);
    return gRtTex[NonUniformResourceIndex(tex)].SampleLevel(gRtSamp, float3(uv, slice), lod);
}

// Does this candidate hit have a hole in it? The only question asked of a ray
// that is after nothing but visibility.
bool rtSolid(uint instance, uint prim, float2 bary)
{
    RtRecord r = gRtRecords[instance];
    if (!(r.flags & RTG_CUT) || r.tex.x == ~0u) return true;
    uint3 i = rtU3(r.ib + (uint64_t)prim * 12);
    uint stride = rtStride(r.format), at = rtUvAt(r.format);
    float3 w = float3(1.0 - bary.x - bary.y, bary);
    float2 uv = rtF2(r.vb + (uint64_t)i.x * stride + at) * w.x + rtF2(r.vb + (uint64_t)i.y * stride + at) * w.y
              + rtF2(r.vb + (uint64_t)i.z * stride + at) * w.z;
    float slice = r.format == RTF_TREE ? floor(rtUnorm8(rtU(r.vb + (uint64_t)i.x * stride + 28)).x * 255.0 + 0.5) : 0.0;
    return rtTexelAt(r.tex.x, uv, slice, 1.0).a > 0.42;
}

// True when nothing stands between.
bool rtClear(float3 o, float3 d, float tmin, float tmax, uint mask)
{
    RayDesc ray; ray.Origin = o; ray.Direction = d; ray.TMin = tmin; ray.TMax = tmax;
    RayQuery<RT_RAY_FLAGS | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> q;
    q.TraceRayInline(gRtScene, RAY_FLAG_NONE, mask, ray);
    while (q.Proceed())
    {
        // Leaves stand still here while the wind moves the drawn ones: the
        // first span is left to the crown's own baked shade.
        if (q.CandidateTriangleRayT() > 0.15 && rtSolid(q.CandidateInstanceID(), q.CandidatePrimitiveIndex(), q.CandidateTriangleBarycentrics()))
            q.CommitNonOpaqueTriangleHit();
    }
    return q.CommittedStatus() == COMMITTED_NOTHING;
}

// Metres to whatever is in the way, -1 when nothing is.
float rtBlocker(float3 o, float3 d, float tmin, float tmax, uint mask)
{
    RayDesc ray; ray.Origin = o; ray.Direction = d; ray.TMin = tmin; ray.TMax = tmax;
    RayQuery<RT_RAY_FLAGS | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> q;
    q.TraceRayInline(gRtScene, RAY_FLAG_NONE, mask, ray);
    while (q.Proceed())
        if (q.CandidateTriangleRayT() > 0.15 && rtSolid(q.CandidateInstanceID(), q.CandidatePrimitiveIndex(), q.CandidateTriangleBarycentrics()))
            q.CommitNonOpaqueTriangleHit();
    return q.CommittedStatus() == COMMITTED_NOTHING ? -1.0 : q.CommittedRayT();
}

struct RtHit { bool hit; float t; uint instance, prim; float2 bary; float3x3 o2w; };

RtHit rtTrace(float3 o, float3 d, float tmin, float tmax, uint mask)
{
    RayDesc ray; ray.Origin = o; ray.Direction = d; ray.TMin = tmin; ray.TMax = tmax;
    RayQuery<RT_RAY_FLAGS> q;
    q.TraceRayInline(gRtScene, RAY_FLAG_NONE, mask, ray);
    while (q.Proceed())
        if (rtSolid(q.CandidateInstanceID(), q.CandidatePrimitiveIndex(), q.CandidateTriangleBarycentrics()))
            q.CommitNonOpaqueTriangleHit();
    RtHit h = (RtHit)0;
    h.hit = q.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
    h.t = h.hit ? q.CommittedRayT() : tmax;
    if (h.hit)
    {
        h.instance = q.CommittedInstanceID();
        h.prim = q.CommittedPrimitiveIndex();
        h.bary = q.CommittedTriangleBarycentrics();
        h.o2w = (float3x3)q.CommittedObjectToWorld3x4();
    }
    return h;
}

// ---------------------------------------------------------------- material ---
struct RtSurf { float3 P, N, base, glow; float rough, metal, ao, mirror; bool leaf; };

float3 rtFac(uint tex, uint b, int row) { return gRtTex[NonUniformResourceIndex(tex)].Load(int4(row, (int)b, 0, 0)).rgb; }
float  rtFacW(uint tex, uint b, int row) { return gRtTex[NonUniformResourceIndex(tex)].Load(int4(row, (int)b, 0, 0)).a; }

// A module's fixed paints, as facTint() in facade.hlsl has them.
float3 rtFacTint(uint slot, uint rows, uint b)
{
    if (slot == 0) return rtFac(rows, b, 0);
    if (slot == 1) return rtFac(rows, b, 5);
    if (slot <= 4) return rtFac(rows, b, (int)slot);
    if (slot <= 6) return rtFac(rows, b, (int)slot + 2);
    if (slot == 8)  return float3(0.026, 0.026, 0.028);
    if (slot == 9)  return float3(0.300, 0.290, 0.270);
    if (slot == 10) return float3(0.400, 0.405, 0.400);
    if (slot == 12) return float3(0.060, 0.058, 0.056);
    if (slot == 13) return float3(0.215, 0.208, 0.196);
    if (slot == 14) return float3(0.500, 0.360, 0.150);
    if (slot == 15) return float3(0.085, 0.150, 0.045);
    if (slot == 16) return float3(0.055, 0.038, 0.026);
    return float3(0.70, 0.69, 0.66);
}

static const float kRtFacMetres[13] = { 3.25, 3.25, 3.2, 1.6, 1.6, 1.6, 1.2, 1.2, 0.8, 1.0, 3.0, 0.6, 2.0 };

void rtFacadeSurface(RtRecord r, uint64_t v0, float2 uv, float3 T, inout RtSurf s, float lodAt)
{
    const uint mat4 = rtU(v0 + 36);
    uint code = mat4 & 255u, slot = (mat4 >> 8) & 255u;
    const float night = r.uv.y, seed = r.extra.z, lit = r.extra.w;
    const uint b = r.uv.x < -0.5 ? (uint)((float)((int)rtU(v0 + 24) >> 24) + 0.5) : (uint)(r.uv.x + 0.5);
    s.ao = (float)((mat4 >> 16) & 255u) / 255.0;
    if (code == 48) code = (uint)(rtFacW(r.tex.z, b, 0) + 0.5);
    else if (code == 49) code = (uint)(rtFacW(r.tex.z, b, 5) + 0.5);
    else if (code == 50) code = (uint)(rtFacW(r.tex.z, b, 2) + 0.5);
    if (code == 32)                                        // glass: dark by day, some rooms lit by night
    {
        s.base = 0.03; s.rough = 0.05; s.mirror = 1.0;
        bool shop = ((mat4 >> 24) & 32u) != 0;
        float on = (lit < (shop ? 0.85 : rtFacW(r.tex.z, b, 8)) ? 1.0 : 0.0) * night;
        float hue = frac(lit * 7.7);
        float3 lamp = hue < 0.60 ? float3(1.0, 0.66, 0.36) : hue < 0.88 ? float3(1.0, 0.82, 0.60) : float3(0.62, 0.78, 1.0);
        s.glow = lamp * on * (shop ? 0.45 : 0.22) * (0.55 + 0.75 * frac(lit * 3.3));
        return;
    }
    if (code == 33)
    {
        float board = floor(saturate(r.uv.w) * 15.99), col = floor(board / 8.0), row = board - col * 8.0;
        s.base = rtTexelAt(r.tex.w, float2((uv.x * 0.984 + 0.008 + col) * 0.5, (uv.y * 0.94 + 0.03 + row) * 0.125), 0.0, 2.0).rgb;
        s.rough = 0.5; return;
    }
    if (code == 34) { s.base = 0.6; s.glow = float3(1.0, 0.72, 0.42) * 2.0 * night; return; }
    if (code >= 13) { s.base = 0.02; s.rough = 0.9; return; }
    float2 m = uv;
    if (r.uv.x < -0.5) m = float2(dot(s.P, T), dot(s.P, cross(s.N, T)));
    const float k = 1.0 / kRtFacMetres[code];
    float4 t = code < 3 ? rtTexel(r.tex.x, m * k, (float)code, lodAt + log2(k), 16.0)
                        : rtTexel(r.tex.y, m * k, (float)(code - 3), lodAt + log2(k), 16.0);
    float3 tint = rtFacTint(slot, r.tex.z, b);
    s.base = t.rgb * lerp(1.0, tint / 0.35, smoothstep(0.03, 0.25, t.a));
    s.rough = code >= 8 && code <= 9 ? 0.55 : 0.85;
}

// `cone` is how fast the ray widens, metres per metre: what the mip is chosen by.
RtSurf rtSurface(RtHit h, float3 o, float3 d, float cone)
{
    RtRecord r = gRtRecords[h.instance];
    RtSurf s;
    s.P = o + d * h.t;
    s.glow = 0.0; s.rough = r.rough; s.metal = r.metal; s.ao = r.ao; s.mirror = 0.0;
    s.leaf = (r.flags & RTG_LEAF) != 0;

    const uint3 i = rtU3(r.ib + (uint64_t)h.prim * 12);
    const uint stride = rtStride(r.format), uvAt = rtUvAt(r.format);
    const uint64_t v0 = r.vb + (uint64_t)i.x * stride, v1 = r.vb + (uint64_t)i.y * stride, v2 = r.vb + (uint64_t)i.z * stride;
    const float3 w = float3(1.0 - h.bary.x - h.bary.y, h.bary);
    float3 n = rtNormal(r, v0, i.x) * w.x + rtNormal(r, v1, i.y) * w.y + rtNormal(r, v2, i.z) * w.z;
    if (!(r.flags & RTG_POSED)) n = mul(h.o2w, n);
    s.N = normalize(n + 1e-7);
    if (dot(s.N, d) > 0.0) s.N = -s.N;                      // a sheet has two sides

    const float2 uv = rtF2(v0 + uvAt) * w.x + rtF2(v1 + uvAt) * w.y + rtF2(v2 + uvAt) * w.z;
    // log2 of the ray's footprint on the surface, in metres, and of uv to the
    // metre there: a billboard stretches one tile over a house front.
    const float lodAt = log2(max(h.t * cone, 1e-4) / max(abs(dot(s.N, d)), 0.15));
    const float3 p0 = rtF3(v0), e1 = mul(h.o2w, rtF3(v1) - p0), e2 = mul(h.o2w, rtF3(v2) - p0);
    const float2 u0 = rtF2(v0 + uvAt), a1 = rtF2(v1 + uvAt) - u0, a2 = rtF2(v2 + uvAt) - u0;
    const float uvAtFoot = lodAt + 0.5 * log2(max(abs(a1.x * a2.y - a1.y * a2.x), 1e-9) / max(length(cross(e1, e2)), 1e-9));
    s.base = 0.5;

    if (r.format == RTF_SIMPLE || r.format == RTF_SKIN)
    {
        const uint colAt = r.format == RTF_SIMPLE ? 16 : 24;
        float3 c = rtF3(v0 + colAt) * w.x + rtF3(v1 + colAt) * w.y + rtF3(v2 + colAt) * w.z;
        const int maps = (int)(r.uv.z + 0.5);
        const bool interior = r.format == RTF_SIMPLE && (maps & 8) && uv.x > 1.5;
        bool ball = false;                                  // an eyeball: painted by its own shader, not by the atlas
        if (r.format == RTF_SKIN)
        {
            const float4 m = rtUnorm8(rtU(v0 + 44));
            s.rough = m.x; s.metal = m.y; s.ao = m.z;
            ball = m.w * 255.0 > 108.5 && m.w * 255.0 < 110.5;
            if (m.w * 255.0 > 103.5 && m.w * 255.0 < 106.5 && m.w * 255.0 > 105.5) c = float3(0.05, 0.033, 0.022);   // a strand carries its shape there
        }
        if (interior) c = 0.4;
        else if (r.format == RTF_SIMPLE)
        {
            if (c.z > 150.0) c -= 200.0;                    // RoadsRender: paint, then road
            else if (c.z > 50.0) c = float3(0.085, 0.088, 0.095);
            if (c.y > 10.0) c.y = c.x;                      // NyEdges: 20 + the dirt on it
        }
        s.base = max(c, 0.0) * r.tint;
        if ((maps & 1) && r.tex.x != ~0u)
        {
            const float k = abs(r.uv.x);
            float2 st = uv * k;
            if (maps & 8 && uv.x <= 1.5 && !interior) st = (uv + 0.5) * k;
            float3 t = rtTexel(r.tex.x, r.uv.x < 0.0 ? uv : st, 0.0, uvAtFoot + (r.uv.x < 0.0 ? 0.0 : log2(max(k, 1e-3))), 16.0).rgb;
            const bool modulate = r.uv.y > 1.5;
            const float mean = max(r.uv.y - 2.0, 0.005);
            if (r.format == RTF_SKIN) s.base = ball ? float3(0.30, 0.28, 0.27) : r.uv.x < 0.0 ? t * r.tint : s.base;
            else s.base = modulate ? s.base * clamp(t / mean, 0.18, 3.0) : t * (interior ? 1.0 : r.tint);
        }
        if ((maps & 4) && r.tex.y != ~0u && r.format == RTF_SIMPLE)
        {
            const float3 orm = rtTexel(r.tex.y, r.uv.x < 0.0 ? uv : uv * abs(r.uv.x), 0.0, uvAtFoot + (r.uv.x < 0.0 ? 0.0 : log2(max(r.uv.x, 1e-3))), 16.0).rgb;
            s.ao *= orm.r; s.rough = orm.g; s.metal = max(s.metal, orm.b);
        }
        if (interior)
        {
            // A pane of the city's towers: interior.hlsli in one line.
            const float pane = 1.0 - smoothstep(0.15, 0.56, s.rough);
            const float2 id = floor(uv);
            const float lit = step(0.55, weatherHash(id.yx + 3.5));
            const float3 lamp = lerp(float3(1, .55, .26), float3(.66, .84, 1), weatherHash(id.yx + 17.5) * 0.7);
            const float night = r.emissive;
            const float3 room = (lerp(float3(.13, .15, .175), float3(.009, .016, .025), saturate(night)) + lamp * lit * (.13 + .71 * saturate(night))) * 0.4;
            s.glow = room * pane; s.base *= 1.0 - pane * 0.9; s.mirror = pane; s.rough = lerp(s.rough, 0.05, pane);
        }
        else s.glow = s.base * r.emissive;
        if (r.flags & RTG_COAT) s.mirror = 0.6;
    }
    else if (r.format == RTF_FACADE)
    {
        const float3 T = normalize(mul(h.o2w, rtSnorm8(rtU(v0 + 24))));
        rtFacadeSurface(r, v0, uv, T, s, lodAt);
    }
    else if (r.format == RTF_PROPS)
    {
        const float4 c0 = rtUnorm8(rtU(v0 + 40)), c1 = rtUnorm8(rtU(v0 + 44));
        const float4 a = rtTexel(r.tex.x, uv, 0.0, uvAtFoot, 5.0);
        const float3 orm = rtTexel(r.tex.y, uv, 0.0, uvAtFoot, 5.0).rgb;
        s.base = a.rgb * c1.rgb * 2.0 * lerp(1.0, r.tint, c0.b);
        s.ao = c0.r * orm.r; s.rough = orm.g; s.metal = orm.b;
        s.glow = s.base * r.tint * (r.emissive * c0.g);
    }
    else if (r.format == RTF_TREE)
    {
        const float slice = floor(rtUnorm8(rtU(v0 + 28)).x * 255.0 + 0.5);
        s.base = rtTexel(r.tex.x, uv, slice, uvAtFoot, 7.0).rgb * (s.leaf ? r.tint : 1.0);
        s.ao = 0.7; s.rough = 0.7;
    }
    else if (r.format == RTF_ROAD)
    {
        const uint m = rtU(v0 + 44) & 255u;
        // asphalt, gutter, kerb, walk, soil, iron: the tile and its metres
        const float layer = m == 0 ? 1.0 : m == 1 ? 4.0 : m == 2 ? 7.0 : m == 3 ? 5.0 : m == 4 ? 8.0 : 9.0;
        const float k = 1.0 / (m == 0 ? 0.9 : m == 1 || m == 3 ? 1.2 : 0.8);
        s.base = rtTexel(r.tex.x, uv * k, layer, lodAt + log2(k), 16.0).rgb;
        s.rough = m == 5 ? 0.5 : 0.85; s.metal = m == 5 ? 1.0 : 0.0;
    }
    else
    {
        const float2 at = s.P.xz * r.uv.x + 0.5;
        const float4 f = r.tex.y == ~0u ? 0.0 : gRtTex[NonUniformResourceIndex(r.tex.y)].SampleLevel(gRtSamp, float3(saturate(at), 0), 0);
        s.base = lerp(r.extra.xyz, r.tint, saturate(f.r));  // paving or soil, and turf
        s.rough = 0.92;
    }

    float ignored = 0.0;
    float3 wn = s.N;
    applyWeatherSurface(s.base, s.rough, ignored, wn, s.P);
    s.base = saturate(s.base);
    return s;
}

// ------------------------------------------------------------------- light ---
float3 rtSky(float3 d, float lod) { return gSpecular.SampleLevel(gIblSamp, d, lod).rgb * gIblParams.y; }

float3 rtLampAt(int i, float3 P, float3 N, out float3 L, out float dist)
{
    float3 toL = gLights[i].posRange.xyz - P;
    float d2 = dot(toL, toL), range = gLights[i].posRange.w;
    dist = sqrt(max(d2, 1e-8)); L = toL / dist;
    if (d2 >= range * range) return 0.0;
    float a = distanceAttenuation(d2, range, max(gLights[i].cone.y - 1.0, 0.0));
    if (gLights[i].cone.y > 0.5)
    {
        float cd = dot(-L, gLights[i].dirInner.xyz), outer = gLights[i].cone.x;
        float t = saturate((cd - outer) / max(gLights[i].dirInner.w - outer, 1e-4));
        a *= t * t;
    }
    return gLights[i].color.rgb * (gLights[i].color.w * a * saturate(dot(N, L)));
}

float rtLum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }

// One lamp out of all of them, in proportion to what it gives here. Returns
// what stands in for the sum, before anybody asks whether the lamp is in sight.
float3 rtPickLamp(float3 P, float3 N, float u, out float3 L, out float dist, out int which)
{
    const int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    float total = 0.0; float3 kept = 0.0; float keptW = 0.0;
    which = -1; L = float3(0, 1, 0); dist = 1.0;
    [loop] for (int i = 0; i < n; ++i)
    {
        float3 l; float dl;
        const float3 e = rtLampAt(i, P, N, l, dl);
        const float w = rtLum(e);
        if (w <= 1e-6) continue;
        total += w;
        const float p = w / total;
        if (u < p) { u /= p; kept = e; keptW = w; L = l; dist = dl; which = i; }
        else u = (u - p) / max(1.0 - p, 1e-6);
    }
    return which < 0 ? 0.0 : kept * (total / keptW);
}

// Light leaving a hit towards where the ray came from.
float3 rtShade(RtSurf s, float3 d, float u, float specular)
{
    const float3 diffuse = s.base * (1.0 - s.metal);
    const float3 o = s.P + s.N * 0.02;
    float3 c = s.glow;
    const float ndl = s.leaf ? 0.35 + 0.4 * saturate(dot(s.N, gLightDir.xyz)) : saturate(dot(s.N, gLightDir.xyz));
    [branch] if (ndl > 0.0 && rtClear(o, gLightDir.xyz, 0.01, 400.0, RTM_ALL))
        c += diffuse * gLightColor.rgb * (ndl / PM_PI);
    float3 L; float dist; int which;
    const float3 lamp = rtPickLamp(o, s.N, u, L, dist, which);
    [branch] if (which >= 0 && rtClear(o, L, 0.01, max(dist - 0.25, 0.02), RTM_LAMPS))
        c += diffuse * lamp / PM_PI;
    // The sky this point sees is not known; a street sees about half of it.
    c += diffuse * gIrradiance.SampleLevel(gIblSamp, s.N, 0).rgb * (gIblParams.y * s.ao * 0.55);
    if (specular > 0.0)
    {
        const float3 f0 = lerp(0.04, s.base, s.metal);
        const float NoV = saturate(-dot(s.N, d));
        const float k = max(s.mirror, 1.0 - s.rough);
        const float3 F = f0 + (k - f0) * pow(1.0 - NoV, 5.0) * step(f0, k);
        c += rtSky(reflect(d, s.N), s.rough * max(gIblParams.x - 1.0, 0.0)) * F * (0.7 * specular);
    }
    return c;
}

#endif
