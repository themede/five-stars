// base.h - what every part of the forge core and every recipe starts from.
//
// The forge works in metres, in the engine's left-handed frame (+X right, +Y up,
// +Z forward), on the engine's own math types. Nothing here depends on D3D.
#pragma once
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <atomic>
#include <thread>
#include "../../src/core/Math.h"

using namespace pm;
static const float kPi = 3.14159265f;
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float sst(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t*t*(3-2*t); }
inline float fr(float x) { return x - std::floor(x); }
inline Vec3 mulv(const Vec3& a, const Vec3& b) { return Vec3(a.x*b.x, a.y*b.y, a.z*b.z); }

namespace forge {
// Runs f(0..n-1) on every hardware thread. Jobs are handed out one at a time,
// so uneven jobs (big pieces next to tiny ones) still balance.
int threadCount();
void parallelFor(int n, const std::function<void(int)>& f);
double now();                       // seconds, monotonic
}
