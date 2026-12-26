#pragma once
// HairKernel.h - shaders/hair_sim.hlsli compiled as C++: the forge lets a style
// come to rest with it and the test proves it, so what is proven is what the
// card runs. Everything lives in pm::hairk; the caller sets `solids` first.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pm { namespace hairk {

typedef uint32_t uint;
struct float3 { float x, y, z; float3() : x(0), y(0), z(0) {} float3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct float4 { float x, y, z, w; float4() : x(0), y(0), z(0), w(0) {} float4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {} };
struct uint4  { uint x = 0, y = 0, z = 0, w = 0; };
inline float3 operator+(float3 a, float3 b) { return float3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline float3 operator-(float3 a, float3 b) { return float3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline float3 operator*(float3 a, float s) { return float3(a.x*s, a.y*s, a.z*s); }
inline float4 operator+(float4 a, float4 b) { return float4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
inline float4 operator*(float4 a, float s) { return float4(a.x*s, a.y*s, a.z*s, a.w*s); }
inline float  dot(float3 a, float3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline float3 cross(float3 a, float3 b) { return float3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }
inline float  length(float3 a) { return std::sqrt(dot(a, a)); }
inline float  saturate(float a) { return a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a; }
inline float  frac(float a) { return a - std::floor(a); }
inline float  max(float a, float b) { return a > b ? a : b; }
inline float  min(float a, float b) { return a < b ? a : b; }
inline uint   max(uint a, uint b) { return a > b ? a : b; }
inline float  abs(float a) { return std::fabs(a); }
using std::sqrt; using std::sin;

inline const float*& solids() { static thread_local const float* s = nullptr; return s; }
inline float hairSolidAt(uint i) { return solids()[i]; }
// All points of all guides, for hairPush(): set them before calling it.
struct Others { const float3* point = nullptr; const float4* rest = nullptr; const uint* by = nullptr; };
inline Others& others() { static thread_local Others o; return o; }
inline float3 hairPointAt(uint i) { return others().point[i]; }
inline float3 hairRestAt(uint i) { const float4& r = others().rest[i]; return float3(r.x, r.y, r.z); }
inline uint   hairBeside(uint i) { return others().by ? others().by[i] : 0xffffffffu; }
inline float3 hairPress(float3 p) { return p; }
#define HAIR_ARRAY(T, name)    T (&name)[HAIR_N]
#define HAIR_ARRAY_IN(T, name) const T (&name)[HAIR_N]
#pragma warning(push)
#pragma warning(disable: 4505)
namespace { 
#include "../../shaders/hair_sim.hlsli"
}
#pragma warning(pop)

// How hair behaves, one set for the forge, the test and the card: HairMove::bend and ::loss.
inline float4 hairBendDefault() { return float4(5200, 1000, 900, 6); }
inline float4 hairLossDefault() { return float4(4.2f, 2.9f, 1.0f, 6); }

}} // namespace pm::hairk
