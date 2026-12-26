// =============================================================================
//  hair_face.hlsl - brows, lashes and beard ride on the skin. Every guide of
//  theirs stands on a triangle of the head mesh; the triangle is moved by the
//  very function that moves the face in the picture (moveFace), and the
//  guide goes with it. So they blink, frown and speak with whatever head is worn.
// =============================================================================
#include "common.hlsli"
#include "hair_shared.hlsli"

struct Hold { uint a, b, c; float u, v; };           // HairHold in HairAsset.h
struct FacePush
{
    uint64_t mesh, hold, rest, pos;                  // SkinVertex, Hold a guide, rest points, where the moved ones go
    float4 turn;                                     // the head bone, from the bind pose
    float3 bind; uint stride;                        // the head bone in the bind pose; bytes of a vertex
    uint guide0, guides;
};
[[vk::push_constant]] FacePush gPush;

float3 turned(float4 q, float3 v) { const float3 t = cross(q.xyz, v)*2.0; return v + t*q.w + cross(q.xyz, t); }

void corner(uint i, out float3 was, out float3 now)
{
    const uint64_t at = gPush.mesh + (uint64_t)i*gPush.stride;
    was = now = vk::RawBufferLoad<float3>(at, 4);
    float3 n = vk::RawBufferLoad<float3>(at + 12, 4);
    // Not applyFaceMotion(): its way for heads without a live face reads the clock of the frame, which no compute pass has bound.
    const int tag = (int)(vk::RawBufferLoad<uint>(at + 44, 4) >> 24);
    if (faceIsHead(tag)) moveFace(now, n, tag, vk::RawBufferLoad<float3>(at + 24, 4));
}
void frame(float3 a, float3 b, float3 c, out float3 x, out float3 y, out float3 z)
{
    x = normalize(b - a + 1e-9); z = normalize(cross(b - a, c - a) + 1e-12); y = cross(z, x);
}

[numthreads(32, 1, 1)]
void CSFace(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= gPush.guides) return;
    const Hold h = vk::RawBufferLoad<Hold>(gPush.hold + (uint64_t)id.x*20, 4);
    float3 a0, a1, b0, b1, c0, c1;
    corner(h.a, a0, a1); corner(h.b, b0, b1); corner(h.c, c0, c1);
    const float w = 1.0 - h.u - h.v;
    const float3 p0 = a0*h.u + b0*h.v + c0*w, p1 = a1*h.u + b1*h.v + c1*w;
    float3 x0, y0, z0, x1, y1, z1; frame(a0, b0, c0, x0, y0, z0); frame(a1, b1, c1, x1, y1, z1);
    for (uint i = 0; i < 16; ++i)
    {
        const uint64_t at = (uint64_t)((gPush.guide0 + id.x)*16 + i)*16;
        const float3 d = vk::RawBufferLoad<float4>(gPush.rest + at, 16).xyz + gPush.bind - p0;
        const float3 q = p1 + x1*dot(d, x0) + y1*dot(d, y0) + z1*dot(d, z0) - gPush.bind;
        vk::RawBufferStore<float4>(gPush.pos + at, float4(turned(gPush.turn, q), 0), 16);
    }
}
