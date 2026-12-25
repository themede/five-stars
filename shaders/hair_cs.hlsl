// =============================================================================
//  hair_cs.hlsl - strand hair before it is drawn. docs/anatomy/HAIR.md.
//    CSMove   the guides, one frame on (hair_sim.hlsli)
//    CSGrow   every hair from its three guides
//    CSSolid  the light grid emptied, the head standing in it
//    CSFill   how much hair is in each cell of it
//    CSLight  how much of it lies towards the sun and towards the sky
//    CSShade  that, read at every point
//    CSCopy   guides into a buffer the processor can read (the check)
//  Everything is reached by address; the push constant is the address of HairFrame.
// =============================================================================
#define HAIR_ARRAY(T, name)    inout T name[16]
#define HAIR_ARRAY_IN(T, name) in T name[16]
#include "hair_shared.hlsli"
float hairSolidAt(uint i);
#include "hair_sim.hlsli"

#define GRID 64

struct HairFrame
{
    HairMove move;
    float4 grid;          // xyz first cell's corner, relative to the head bone; w the cell
    float4 sun;           // xyz towards the sun, w metres of width of one drawn hair
    float4 frizz;         // x metres at the tip of a tame hair, y of a wild one, z how far locks close 0..1, w lift off the skin
    uint4  draw;          // x hairs, y points of a hair, z every n-th hair fills the grid
    uint2  pos, vel, rest, aim, guide, solid, strand, line_, cell, light, copy, pad;
};
struct Push { uint64_t frame; };
[[vk::push_constant]] Push gPush;
struct Cell { uint n; };

static HairFrame F;
void open() { F = vk::RawBufferLoad<HairFrame>(gPush.frame, 8); }
float4 rd4(uint2 a, uint i) { return vk::RawBufferLoad<float4>(hairAddr(a) + (uint64_t)i*16, 16); }
float hairSolidAt(uint i) { return vk::RawBufferLoad<float>(hairAddr(F.solid) + (uint64_t)i*4, 4); }

[numthreads(32, 1, 1)]
void CSMove(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= F.move.count.x) return;
    const uint at = id.x*HAIR_N;
    float3 p[16], v[16]; float4 rest[16], aim[16];
    [unroll] for (uint i = 0; i < 16; ++i) { p[i] = rd4(F.pos, at + i).xyz; v[i] = rd4(F.vel, at + i).xyz; rest[i] = rd4(F.rest, at + i); aim[i] = rd4(F.aim, at + i); }
    const float2 g = vk::RawBufferLoad<float2>(hairAddr(F.guide) + (uint64_t)id.x*8, 8);
    hairGuide(F.move, p, v, rest, aim, g.x, g.y);
    [unroll] for (uint k = 0; k < 16; ++k)
    {
        vk::RawBufferStore<float4>(hairAddr(F.pos) + (uint64_t)(at + k)*16, float4(p[k], 0), 16);
        vk::RawBufferStore<float4>(hairAddr(F.vel) + (uint64_t)(at + k)*16, float4(v[k], 0), 16);
    }
}

float3 curve(float3 g[16], float t)
{
    const float x = saturate(t)*15.0; const int i = min((int)x, 14); const float f = x - i;
    const float3 a = g[max(i - 1, 0)], b = g[i], c = g[i + 1], d = g[min(i + 2, 15)];
    return b + 0.5*f*(c - a + f*(2.0*a - 5.0*b + 4.0*c - d + f*(3.0*(b - c) + d - a)));
}

[numthreads(32, 1, 1)]
void CSGrow(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= F.draw.x) return;
    const HairStrandRaw s = vk::RawBufferLoad<HairStrandRaw>(hairAddr(F.strand) + (uint64_t)id.x*32, 4);
    const uint g0 = s.g01 & 0xffffu, g1 = s.g01 >> 16, g2 = s.g2seed & 0xffffu, seed = s.g2seed >> 16;
    float3 a[16], b[16], c[16];
    [unroll] for (uint i = 0; i < 16; ++i) { a[i] = rd4(F.pos, g0*16 + i).xyz; b[i] = rd4(F.pos, g1*16 + i).xyz; c[i] = rd4(F.pos, g2*16 + i).xyz; }
    const float w0 = (float)(s.share & 0xffffu)/65535.0, w1 = (float)(s.share >> 16)/65535.0, w2 = saturate(1.0 - w0 - w1);
    const float len = (float)(s.look & 255u)/255.0, keep = (float)((s.look >> 8) & 255u)/255.0, stray = (float)(s.look >> 24)/255.0;
    const float4 turn = F.move.headRot1;
    const float3 root = hairTurn(turn, s.root);
    const float r0 = hairHash(seed*3u + 1u), r1 = hairHash(seed*3u + 2u), r2 = hairHash(seed*3u + 3u);
    const float3 ax = hairTurn(turn, normalize(float3(r0 - 0.5, 0.35*(r1 - 0.5), r2 - 0.5) + 1e-3)), ay = hairTurn(turn, normalize(float3(r2 - 0.5, 0.35*(r0 - 0.5), 0.5 - r1) + 1e-3));
    const float amp = lerp(F.frizz.x, F.frizz.y, stray*stray);
    const uint n = F.draw.y;
    for (uint j = 0; j < n; ++j)
    {
        const float t = (float)j/(float)(n - 1)*len;
        const float3 ca = curve(a, t);
        float3 p = root + (ca - a[0])*w0 + (curve(b, t) - b[0])*w1 + (curve(c, t) - c[0])*w2;
        const float3 off = p - ca; const float far = length(off);
        p -= off*(keep*F.frizz.z*smoothstep(0.03, 0.65, t)*saturate(1.6 - far*50.0));
        const float grow_ = t*(0.35 + 0.65*t);
        p += ax*(amp*grow_*sin(t*(5.0 + 9.0*r1) + r0*6.28)) + ay*(amp*grow_*sin(t*(6.0 + 11.0*r2) + r1*6.28));
        if (j > 0)
        {
            const float4 d = hairSolid(F.move.head, hairUnturn(turn, p));
            const float want = F.frizz.w*saturate(t*12.0);
            if (d.w < want) p += hairTurn(turn, d.xyz)*(want - d.w);
        }
        vk::RawBufferStore<uint4>(hairAddr(F.line_) + (uint64_t)(id.x*n + j)*16, uint4(asuint(p), 0), 16);
    }
}

uint cellOf(int3 c) { return (uint)c.x + GRID*((uint)c.y + GRID*(uint)c.z); }

[numthreads(64, 1, 1)]
void CSSolid(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= GRID*GRID*GRID) return;
    const float3 p = F.grid.xyz + (float3(id.x % GRID, (id.x/GRID) % GRID, id.x/(GRID*GRID)) + 0.5)*F.grid.w;
    const float d = min(hairSolid(F.move.head, hairUnturn(F.move.headRot1, p)).w, hairSolid(F.move.trunk, hairUnturn(F.move.trunkRot1, p - F.move.trunkPos1.xyz)).w);
    vk::RawBufferStore<uint>(hairAddr(F.cell) + (uint64_t)id.x*4, d < -0.5*F.grid.w ? 0x40000000u : 0u, 4);
}

[numthreads(64, 1, 1)]
void CSFill(uint3 id : SV_DispatchThreadID)
{
    open();
    const uint n = F.draw.y, h = id.x/n, j = id.x % n;
    const uint hair = h*F.draw.z;
    if (hair >= F.draw.x || j + 1 >= n) return;
    const float3 p = asfloat(vk::RawBufferLoad<uint4>(hairAddr(F.line_) + (uint64_t)(hair*n + j)*16, 16).xyz);
    const float3 q = asfloat(vk::RawBufferLoad<uint4>(hairAddr(F.line_) + (uint64_t)(hair*n + j + 1)*16, 16).xyz);
    const float3 g = (lerp(p, q, hairHash(id.x)) - F.grid.xyz)/F.grid.w;
    const int3 c = (int3)floor(g);
    if (any(c < 0) || any(c >= GRID)) return;
    // Optical depth per metre: what the hair covers, over the cell. Kept in 1/64.
    const float m = length(q - p)*F.sun.w*(float)F.draw.z/(F.grid.w*F.grid.w*F.grid.w);
    vk::BufferPointer<Cell> to = vk::BufferPointer<Cell>(hairAddr(F.cell) + (uint64_t)cellOf(c)*4);
    uint was; InterlockedAdd(to.Get().n, (uint)(m*64.0 + 0.5), was);
}

float dense(int3 c)
{
    if (any(c < 0) || any(c >= GRID)) return 0;
    const uint v = vk::RawBufferLoad<uint>(hairAddr(F.cell) + (uint64_t)cellOf(c)*4, 4);
    return v >= 0x40000000u ? 900.0 : (float)v/64.0;
}
float denseAt(float3 g)
{
    g -= 0.5; const int3 c = (int3)floor(g); const float3 f = g - c;
    const float a = lerp(lerp(dense(c), dense(c + int3(1,0,0)), f.x), lerp(dense(c + int3(0,1,0)), dense(c + int3(1,1,0)), f.x), f.y);
    const float b = lerp(lerp(dense(c + int3(0,0,1)), dense(c + int3(1,0,1)), f.x), lerp(dense(c + int3(0,1,1)), dense(c + int3(1,1,1)), f.x), f.y);
    return lerp(a, b, f.z);
}

static const float4 kSky[8] = {
    float4( 0.00, 1.00, 0.00, 1.5), float4( 0.85, 0.52, 0.00, 1.0), float4(-0.42, 0.52, 0.74, 1.0), float4(-0.42, 0.52,-0.74, 1.0),
    float4( 0.49,-0.10, 0.86, 0.7), float4(-0.99,-0.10, 0.00, 0.7), float4( 0.49,-0.10,-0.86, 0.7), float4( 0.00,-1.00, 0.00, 0.35) };

[numthreads(64, 1, 1)]
void CSLight(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= GRID*GRID*GRID) return;
    const float3 g = float3(id.x % GRID, (id.x/GRID) % GRID, id.x/(GRID*GRID)) + 0.5;
    float sun = 0;
    [loop] for (int k = 0; k < 22 && sun < 24.0; ++k) sun += denseAt(g + F.sun.xyz*(0.9 + (float)k))*F.grid.w;
    float open_ = 0, all = 0;
    for (int d = 0; d < 8; ++d)
    {
        float tau = 0, at = 1.2;
        for (int s = 0; s < 5; ++s) { const float step_ = 0.9 + 0.8*(float)s; tau += dense((int3)floor(g + kSky[d].xyz*(at + 0.5*step_)))*step_*F.grid.w; at += step_; }
        open_ += exp(-0.26*tau)*kSky[d].w; all += kSky[d].w;
    }
    vk::RawBufferStore<float2>(hairAddr(F.light) + (uint64_t)id.x*8, float2(sun, open_/all), 8);
}

float2 lit(int3 c) { c = clamp(c, 0, GRID - 1); return vk::RawBufferLoad<float2>(hairAddr(F.light) + (uint64_t)cellOf(c)*8, 8); }

[numthreads(64, 1, 1)]
void CSShade(uint3 id : SV_DispatchThreadID)
{
    open();
    const uint n = F.draw.y; if (id.x >= F.draw.x) return;
    for (uint j = 0; j < n; ++j)
    {
        const uint64_t at = hairAddr(F.line_) + (uint64_t)(id.x*n + j)*16;
        const float3 p = asfloat(vk::RawBufferLoad<uint4>(at, 16).xyz);
        const float3 g = (p - F.grid.xyz)/F.grid.w - 0.5; const int3 c = (int3)floor(g); const float3 f = g - c;
        const float2 a = lerp(lerp(lit(c), lit(c + int3(1,0,0)), f.x), lerp(lit(c + int3(0,1,0)), lit(c + int3(1,1,0)), f.x), f.y);
        const float2 b = lerp(lerp(lit(c + int3(0,0,1)), lit(c + int3(1,0,1)), f.x), lerp(lit(c + int3(0,1,1)), lit(c + int3(1,1,1)), f.x), f.y);
        const float2 l = lerp(a, b, f.z);
        vk::RawBufferStore<uint>(at + 12, f32tof16(l.x) | (f32tof16(l.y) << 16), 4);
    }
}

[numthreads(64, 1, 1)]
void CSCopy(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= F.move.count.x*16) return;
    vk::RawBufferStore<float4>(hairAddr(F.copy) + (uint64_t)id.x*16, rd4(F.pos, id.x), 16);
}
