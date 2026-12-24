// =============================================================================
//  rt_skin.hlsl - vertices for the acceleration structures, where the ones in
//  the vertex buffer are not where the triangle ends up. See gpu/RayScene.h.
//
//    CSSkin  a person: exactly the moves the vertex shaders make (skinned.hlsl,
//            prepass.hlsl), so a ray and a pixel agree about where a sleeve is.
//            16 bytes out: position, octahedral normal.
//    CSBake  a facade module: its corners pushed out to the size of the hole.
//            12 bytes out, one vertex to an index.
// =============================================================================
#include "common.hlsli"

struct Push { uint64_t src, dst, idx; uint count, stride; float3 half3; float speech; };
[[vk::push_constant]] Push gPush;

uint   u32(uint64_t a)  { return vk::RawBufferLoad<uint>(a, 4); }
float3 f3(uint64_t a)   { return vk::RawBufferLoad<float3>(a, 4); }
uint4  bytes(uint v)    { return uint4(v, v >> 8, v >> 16, v >> 24) & 255u; }

uint octPack(float3 n)
{
    n /= max(abs(n.x) + abs(n.y) + abs(n.z), 1e-6);
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * float2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    int2 q = (int2)round(clamp(n.xy, -1.0, 1.0) * 32767.0);
    return ((uint)q.x & 0xffffu) | ((uint)q.y << 16);
}

[numthreads(64, 1, 1)]
void CSSkin(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= gPush.count) return;
    const uint64_t v = gPush.src + (uint64_t)id.x * gPush.stride;
    float3 pos = f3(v), nrm = f3(v + 12), col = f3(v + 24);
    const float slice = (float)(u32(v + 44) >> 24) / 255.0;
    // The portrait's jaw reads the speech level out of the object constants,
    // which a compute pass has none of: a mouth in a mirror stays shut.
    applyHairMotion(pos, slice, col);
    float3 t = nrm;
    applyFingerCurl(pos, nrm, t, slice);
    float3 p, n;
    skin((float4)bytes(u32(v + 40)) / 255.0, bytes(u32(v + 36)), pos, nrm, p, n);
    applyClothBunch(p, n, slice);
    const uint64_t o = gPush.dst + (uint64_t)id.x * 16;
    vk::RawBufferStore<float3>(o, p, 4);
    vk::RawBufferStore<uint>(o + 12, octPack(n), 4);
}

[numthreads(64, 1, 1)]
void CSBake(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= gPush.count) return;
    const uint64_t v = gPush.src + (uint64_t)u32(gPush.idx + (uint64_t)id.x * 4) * gPush.stride;
    const uint a = u32(v + 12), b = u32(v + 16);
    const float3 anchor = float3((float)((int)(a << 16) >> 16), (float)((int)a >> 16), (float)((int)(b << 16) >> 16)) / 32767.0;
    vk::RawBufferStore<float3>(gPush.dst + (uint64_t)id.x * 12, f3(v) + anchor * 4.0 * gPush.half3, 4);
}
