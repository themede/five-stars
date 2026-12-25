// =============================================================================
//  hair_cs.hlsl - strand hair before it is drawn. docs/anatomy/HAIR.md.
//    CSMove   the guides, one frame on (hair_sim.hlsli)
//    CSPush   locks kept off each other, and out of a hat
//    CSGrow   every hair from its three guides
//    CSSolid  the light grid emptied, the head standing in it
//    CSFill   how much hair is in each cell of it
//    CSLight  how much of it lies towards the sun and towards the sky
//    CSShade  that, read at every point
//    CSCopy   guides into a buffer the processor can read (the check)
//  Everything is reached by address; the push constant names the frame and the piece of hair.
// =============================================================================
#define HAIR_ARRAY(T, name)    inout T name[16]
#define HAIR_ARRAY_IN(T, name) in T name[16]
#include "hair_shared.hlsli"
float hairSolidAt(uint i);
float3 hairPointAt(uint i);
float3 hairRestAt(uint i);
uint   hairBeside(uint i);
float3 hairPress(float3 p);
#include "hair_sim.hlsli"

#define GRID ((int)F.draw.x)
#define GRIDU (F.draw.x)

struct HairFrame
{
    HairMove move;
    float4 grid;          // xyz first cell's corner, relative to the head bone; w the cell
    float4 sun;           // xyz towards the sun, w metres of width of one drawn hair of the scalp
    float4 frizz;         // x metres at the tip of a tame hair, y of a wild one, z how far locks close 0..1, w lift off the skin
    float4 hat;           // xyz the middle of the hat in head space, w 1 = one is worn
    float4 wet;           // x how wet the hair is, y how far hairs wind round their lock, metres, z how long a turn is
    uint4  draw;          // x cells of the light grid along a side, y 1 = CSPush runs, z rows of the hat, w its columns
    uint2  pos, was, vel, rest, aim, guide, solid, by, strand, line_, cell, light, hats, copy;
};
[[vk::push_constant]] HairPush gPush;
struct Cell { uint n; };

static HairFrame F;
void open() { F = vk::RawBufferLoad<HairFrame>(gPush.frame, 8); }
float4 rd4(uint2 a, uint i) { return vk::RawBufferLoad<float4>(hairAddr(a) + (uint64_t)i*16, 16); }
float3 hairPointAt(uint i) { return rd4(F.was, i).xyz; }
float3 hairRestAt(uint i) { return rd4(F.rest, i).xyz; }
uint   hairBeside(uint i) { return vk::RawBufferLoad<uint>(hairAddr(F.by) + (uint64_t)i*4, 4); }
// A hat is a table of distances from the middle of the head, by height and direction.
float3 hairPress(float3 p)
{
    if (F.hat.w < 0.5) return p;
    const float3 d = p - F.hat.xyz; const float r = length(d);
    if (r < 0.02 || d.y < -0.07) return p;
    const float el = asin(clamp(d.y/r, -1.0, 1.0))*57.29578, az = atan2(d.x, d.z)/6.2831853;
    const float rows = (float)F.draw.z, cols = (float)F.draw.w;
    const int j = (int)clamp((el + 30.0)/120.0*(rows - 1.0), 0.0, rows - 1.001), i = (int)((az - floor(az))*cols) % (int)F.draw.w;
    float in_ = 9.0;
    for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b)
    {
        const float t = vk::RawBufferLoad<float>(hairAddr(F.hats) + (uint64_t)((j + a)*(int)F.draw.w + (i + b) % (int)F.draw.w)*4, 4);
        if (t > 0.0) in_ = min(in_, t);
    }
    in_ -= 0.003;
    return in_ < 8.0 && r > in_ ? F.hat.xyz + d*(in_/r) : p;
}
float hairSolidAt(uint i) { return vk::RawBufferLoad<float>(hairAddr(F.solid) + (uint64_t)i*4, 4); }

[numthreads(32, 1, 1)]
void CSMove(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= gPush.guides) return;
    const uint at = (gPush.guide0 + id.x)*HAIR_N;
    float3 p[16], v[16]; float4 rest[16], aim[16];
    [unroll] for (uint i = 0; i < 16; ++i) { p[i] = rd4(F.pos, at + i).xyz; v[i] = rd4(F.vel, at + i).xyz; rest[i] = rd4(F.rest, at + i); aim[i] = rd4(F.aim, at + i); }
    const float4 g = rd4(F.guide, gPush.guide0 + id.x);
    hairGuide(F.move, p, v, rest, aim, g.x, g.y, g.z);
    const uint2 to = F.draw.y ? F.was : F.pos;                      // with CSPush to follow, it has the last word
    [unroll] for (uint k = 0; k < 16; ++k)
    {
        vk::RawBufferStore<float4>(hairAddr(to) + (uint64_t)(at + k)*16, float4(p[k], 0), 16);
        vk::RawBufferStore<float4>(hairAddr(F.vel) + (uint64_t)(at + k)*16, float4(v[k], 0), 16);
    }
}

[numthreads(32, 1, 1)]
void CSPush(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= gPush.guides) return;
    const uint g = gPush.guide0 + id.x, at = g*HAIR_N;
    float3 p[16]; float4 rest[16];
    [unroll] for (uint i = 0; i < 16; ++i) { p[i] = rd4(F.was, at + i).xyz; rest[i] = rd4(F.rest, at + i); }
    hairPush(F.move, g, p, rest, rd4(F.guide, g).x);
    [unroll] for (uint k = 0; k < 16; ++k) vk::RawBufferStore<float4>(hairAddr(F.pos) + (uint64_t)(at + k)*16, float4(p[k], 0), 16);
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
    if (id.x >= gPush.strands) return;
    const HairStrandRaw s = vk::RawBufferLoad<HairStrandRaw>(hairAddr(F.strand) + (uint64_t)(gPush.strand0 + id.x)*32, 4);
    const bool scalp = gPush.kind == 0;
    const uint g0 = s.g01 & 0xffffu, g1 = s.g01 >> 16, g2 = s.g2seed & 0xffffu, seed = s.g2seed >> 16;
    float3 a[16], b[16], c[16];
    [unroll] for (uint i = 0; i < 16; ++i) { a[i] = rd4(F.pos, g0*16 + i).xyz; b[i] = rd4(F.pos, g1*16 + i).xyz; c[i] = rd4(F.pos, g2*16 + i).xyz; }
    const float w0 = (float)(s.share & 0xffffu)/65535.0, w1 = (float)(s.share >> 16)/65535.0, w2 = saturate(1.0 - w0 - w1);
    const float len = (float)(s.look & 255u)/255.0, keep = (float)((s.look >> 8) & 255u)/255.0, stray = (float)(s.look >> 24)/255.0;
    const float4 turn = F.move.headRot1;
    float3 root = hairTurn(turn, s.root);
    if (!scalp)                                                     // the skin it stands on has moved
        root += (a[0] - hairTurn(turn, rd4(F.rest, g0*16).xyz))*w0 + (b[0] - hairTurn(turn, rd4(F.rest, g1*16).xyz))*w1 + (c[0] - hairTurn(turn, rd4(F.rest, g2*16).xyz))*w2;
    const float r0 = hairHash(seed*3u + 1u), r1 = hairHash(seed*3u + 2u), r2 = hairHash(seed*3u + 3u);
    const float3 ax = hairTurn(turn, normalize(float3(r0 - 0.5, 0.35*(r1 - 0.5), r2 - 0.5) + 1e-3)), ay = hairTurn(turn, normalize(float3(r2 - 0.5, 0.35*(r0 - 0.5), 0.5 - r1) + 1e-3));
    // Water draws the hairs of a lock together and takes the unruly ones in.
    const float wet = F.wet.x, amp = lerp(F.frizz.x, F.frizz.y, stray*stray)*(scalp ? 1.0 - 0.9*wet : 0.0), close = lerp(keep, 1.0, 0.85*wet)*lerp(F.frizz.z, 1.0, wet);
    const uint n = gPush.points;
    // A curl: the hairs of a lock wind together, each a little apart from the next.
    const float4 guide = rd4(F.guide, g0); const float coil = scalp ? F.wet.y*(1.0 - 0.45*wet) : 0.0, round_ = guide.x*15.0/max(F.wet.z*(0.85 + 0.3*frac(guide.y*3.1)), 0.004);
    for (uint j = 0; j < n; ++j)
    {
        const float t = (float)j/(float)(n - 1)*len;
        const float3 ca = curve(a, t);
        float3 p = root + (ca - a[0])*w0 + (curve(b, t) - b[0])*w1 + (curve(c, t) - c[0])*w2;
        const float3 off = p - ca; const float far = length(off);
        // A lock closes early on and comes to a point at its end.
        if (scalp) p -= off*(saturate(close*(smoothstep(0.03, 0.60, t) + 0.35*smoothstep(0.60, 1.0, t)))*saturate(1.6 - far*50.0));
        if (coil > 0.0)
        {
            const float3 T = normalize(curve(a, t + 0.03) - curve(a, t - 0.03) + float3(0, 1e-6, 0)), B = normalize(cross(T, float3(0.31, 0.2, 0.93))), C = cross(T, B);
            const float turn_ = 6.2831853*t*round_ + guide.y*2.0 + 0.7*(r0 - 0.5), far_ = coil*smoothstep(0.0, 0.012, t*guide.x*15.0)*(0.75 + 0.45*r1);
            p += (B*cos(turn_) + C*sin(turn_))*far_;
        }
        const float grow_ = t*(0.35 + 0.65*t);
        p += ax*(amp*grow_*sin(t*(5.0 + 9.0*r1) + r0*6.28)) + ay*(amp*grow_*sin(t*(6.0 + 11.0*r2) + r1*6.28));
        if (j > 0 && scalp)
        {
            p = hairTurn(turn, hairPress(hairUnturn(turn, p)));
            const float4 d = hairSolid(F.move.head, hairUnturn(turn, p));
            const float want = F.frizz.w*saturate(t*12.0);
            if (d.w < want) p += hairTurn(turn, d.xyz)*(want - d.w);
        }
        vk::RawBufferStore<uint4>(hairAddr(F.line_) + (uint64_t)(gPush.line0 + id.x*n + j)*16, uint4(asuint(p), 0), 16);
    }
}

uint cellOf(int3 c) { return (uint)c.x + GRIDU*((uint)c.y + GRIDU*(uint)c.z); }
float3 middleOf(uint i) { return float3(i % GRIDU, (i/GRIDU) % GRIDU, i/(GRIDU*GRIDU)) + 0.5; }

[numthreads(64, 1, 1)]
void CSSolid(uint3 id : SV_DispatchThreadID)
{
    open();
    if (id.x >= GRIDU*GRIDU*GRIDU) return;
    const float3 p = F.grid.xyz + middleOf(id.x)*F.grid.w;
    const float d = min(hairSolid(F.move.head, hairUnturn(F.move.headRot1, p)).w, hairSolid(F.move.trunk, hairUnturn(F.move.trunkRot1, p - F.move.trunkPos1.xyz)).w);
    vk::RawBufferStore<uint>(hairAddr(F.cell) + (uint64_t)id.x*4, d < -0.5*F.grid.w ? 0x40000000u : 0u, 4);
}

[numthreads(64, 1, 1)]
void CSFill(uint3 id : SV_DispatchThreadID)
{
    open();
    const uint n = gPush.points, h = id.x/n, j = id.x % n;
    const uint hair = h*gPush.every;
    if (hair >= gPush.strands || j + 1 >= n) return;
    const float3 p = asfloat(vk::RawBufferLoad<uint4>(hairAddr(F.line_) + (uint64_t)(gPush.line0 + hair*n + j)*16, 16).xyz);
    const float3 q = asfloat(vk::RawBufferLoad<uint4>(hairAddr(F.line_) + (uint64_t)(gPush.line0 + hair*n + j + 1)*16, 16).xyz);
    const float3 g = (lerp(p, q, hairHash(id.x)) - F.grid.xyz)/F.grid.w;
    const int3 c = (int3)floor(g);
    if (any(c < 0) || any(c >= GRID)) return;
    // Optical depth per metre: what the hair covers, over the cell. Kept in 1/64.
    const float m = length(q - p)*F.sun.w*(float)gPush.every/(F.grid.w*F.grid.w*F.grid.w);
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
    if (id.x >= GRIDU*GRIDU*GRIDU) return;
    const float3 g = middleOf(id.x);
    float sun = 0;
    const float pace = 0.0075/F.grid.w;                             // steps are metres, whatever the cell
    [loop] for (int k = 0; k < 20 && sun < 24.0; ++k) sun += denseAt(g + F.sun.xyz*(pace*(0.9 + (float)k)))*0.0075;
    float open_ = 0, all = 0;
    for (int d = 0; d < 8; ++d)
    {
        float tau = 0, at = 1.2;
        for (int s = 0; s < 5; ++s) { const float step_ = 0.9 + 0.8*(float)s; tau += dense((int3)floor(g + kSky[d].xyz*((at + 0.5*step_)*pace)))*step_*0.0075; at += step_; }
        open_ += exp(-0.26*tau)*kSky[d].w; all += kSky[d].w;
    }
    vk::RawBufferStore<float2>(hairAddr(F.light) + (uint64_t)id.x*8, float2(sun, open_/all), 8);
}

float2 lit(int3 c) { c = clamp(c, 0, GRID - 1); return vk::RawBufferLoad<float2>(hairAddr(F.light) + (uint64_t)cellOf(c)*8, 8); }

[numthreads(64, 1, 1)]
void CSShade(uint3 id : SV_DispatchThreadID)
{
    open();
    const uint n = gPush.points; if (id.x >= gPush.strands) return;
    for (uint j = 0; j < n; ++j)
    {
        const uint64_t at = hairAddr(F.line_) + (uint64_t)(gPush.line0 + id.x*n + j)*16;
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
