// =============================================================================
//  Math.h - minimal engine math.
//  Conventions:
//    * Left-handed coords (as in D3D): +X right, +Y up, +Z forward.
//    * Row-major matrices, row-vector math: v2 = v * M.
//      Rows 0..2 are the basis, row 3 is translation.
//    * Hamilton quaternions: rotate(a*b, v) == rotate(a, rotate(b, v)).
// =============================================================================
#pragma once
#include <cmath>
#include <algorithm>

namespace pm {

constexpr float PI      = 3.14159265358979f;
constexpr float TWO_PI  = 6.28318530717959f;
constexpr float HALF_PI = 1.57079632679490f;
constexpr float DEG2RAD = PI / 180.0f;
constexpr float RAD2DEG = 180.0f / PI;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float saturate(float v)                 { return clampf(v, 0.0f, 1.0f); }
inline float lerpf(float a, float b, float t)  { return a + (b - a) * t; }
inline float sq(float v)                       { return v * v; }
inline float signf(float v)                    { return v < 0.0f ? -1.0f : 1.0f; }
inline float smoothstep01(float t)             { t = saturate(t); return t * t * (3.0f - 2.0f * t); }
inline float smootherstep01(float t)           { t = saturate(t); return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); }
inline float invlerp(float a, float b, float v){ return (b - a) != 0.0f ? saturate((v - a) / (b - a)) : 0.0f; }
inline float wrap01(float v)                   { v -= std::floor(v); return v; }

// Angle wrapped into [-PI, PI]
inline float wrapPi(float a) {
    a = std::fmod(a + PI, TWO_PI);
    if (a < 0.0f) a += TWO_PI;
    return a - PI;
}

// Framerate independent exponential smoothing.
inline float damp(float cur, float target, float lambda, float dt) {
    return lerpf(cur, target, 1.0f - std::exp(-lambda * dt));
}
inline float dampAngle(float cur, float target, float lambda, float dt) {
    return cur + wrapPi(target - cur) * (1.0f - std::exp(-lambda * dt));
}
inline float moveTowards(float cur, float target, float maxDelta) {
    float d = target - cur;
    if (std::fabs(d) <= maxDelta) return target;
    return cur + signf(d) * maxDelta;
}

// ---------------------------------------------------------------- Vec3 ------
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() = default;
    Vec3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
    explicit Vec3(float s) : x(s), y(s), z(s) {}

    Vec3 operator-()               const { return Vec3(-x, -y, -z); }
    Vec3 operator+(const Vec3& o)  const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o)  const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s)        const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator/(float s)        const { return Vec3(x / s, y / s, z / s); }
    Vec3 operator*(const Vec3& o)  const { return Vec3(x * o.x, y * o.y, z * o.z); }
    Vec3& operator+=(const Vec3& o){ x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o){ x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s)      { x *= s; y *= s; z *= s; return *this; }
};

inline Vec3  operator*(float s, const Vec3& v) { return v * s; }
inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3  cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline float length(const Vec3& v)   { return std::sqrt(dot(v, v)); }
inline float lengthSq(const Vec3& v) { return dot(v, v); }
inline float lengthXZ(const Vec3& v) { return std::sqrt(v.x * v.x + v.z * v.z); }
inline Vec3  normalize(const Vec3& v) {
    float l = length(v);
    return l > 1e-8f ? v * (1.0f / l) : Vec3(0, 0, 0);
}
inline Vec3 normalizeSafe(const Vec3& v, const Vec3& fallback) {
    float l = length(v);
    return l > 1e-8f ? v * (1.0f / l) : fallback;
}
inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
inline Vec3 dampV(const Vec3& a, const Vec3& b, float lambda, float dt) {
    return lerp(a, b, 1.0f - std::exp(-lambda * dt));
}
inline Vec3 minV(const Vec3& a, const Vec3& b) { return Vec3(std::min(a.x,b.x), std::min(a.y,b.y), std::min(a.z,b.z)); }
inline Vec3 maxV(const Vec3& a, const Vec3& b) { return Vec3(std::max(a.x,b.x), std::max(a.y,b.y), std::max(a.z,b.z)); }
inline Vec3 projectOnPlane(const Vec3& v, const Vec3& n) { return v - n * dot(v, n); }
// Outward normal of y = h(x, z) from four height samples. The engine is
// left-handed; this is (-dh/dx, 1, -dh/dz), refused if it has gone past a
// wall. Same helper the tyres, the feet and Ground::sample all use, so a
// slope cannot mean three different things.
inline Vec3 heightFieldNormal(float hL, float hR, float hD, float hU, float eps) {
    const float inv = 0.5f / std::max(eps, 1.0e-4f);
    Vec3 n((hL - hR) * inv, 1.0f, (hD - hU) * inv);
    if (n.y < 0.20f) return Vec3(0, 1, 0);
    return normalize(n);
}
inline Vec3 clampLength(const Vec3& v, float maxLen) {
    float l = length(v);
    return (l > maxLen && l > 1e-8f) ? v * (maxLen / l) : v;
}

// ---------------------------------------------------------------- Quat ------
struct Quat {
    float x = 0, y = 0, z = 0, w = 1;
    Quat() = default;
    Quat(float X, float Y, float Z, float W) : x(X), y(Y), z(Z), w(W) {}

    static Quat identity() { return Quat(0, 0, 0, 1); }

    static Quat axisAngle(const Vec3& axis, float rad) {
        Vec3 a = normalize(axis);
        float h = rad * 0.5f, s = std::sin(h);
        return Quat(a.x * s, a.y * s, a.z * s, std::cos(h));
    }
    static Quat rotX(float r) { float h = r * 0.5f; return Quat(std::sin(h), 0, 0, std::cos(h)); }
    static Quat rotY(float r) { float h = r * 0.5f; return Quat(0, std::sin(h), 0, std::cos(h)); }
    static Quat rotZ(float r) { float h = r * 0.5f; return Quat(0, 0, std::sin(h), std::cos(h)); }
};

inline Quat operator*(const Quat& a, const Quat& b) {
    return Quat(
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z);
}
inline Quat conjugate(const Quat& q) { return Quat(-q.x, -q.y, -q.z, q.w); }
inline float dot(const Quat& a, const Quat& b) { return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w; }
inline Quat normalize(const Quat& q) {
    float l = std::sqrt(dot(q, q));
    if (l < 1e-8f) return Quat::identity();
    float inv = 1.0f / l;
    return Quat(q.x * inv, q.y * inv, q.z * inv, q.w * inv);
}
inline Quat inverse(const Quat& q) { return conjugate(q); }  // unit quats only

inline Vec3 rotate(const Quat& q, const Vec3& v) {
    Vec3 u(q.x, q.y, q.z);
    Vec3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}

inline Quat nlerp(const Quat& a, Quat b, float t) {
    if (dot(a, b) < 0.0f) { b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w; }
    return normalize(Quat(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t),
                          lerpf(a.z, b.z, t), lerpf(a.w, b.w, t)));
}
inline Quat slerp(const Quat& a, Quat b, float t) {
    float d = dot(a, b);
    if (d < 0.0f) { b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w; d = -d; }
    if (d > 0.9995f) return nlerp(a, b, t);
    float th = std::acos(clampf(d, -1.0f, 1.0f));
    float s  = std::sin(th);
    float wa = std::sin((1.0f - t) * th) / s;
    float wb = std::sin(t * th) / s;
    return Quat(a.x*wa + b.x*wb, a.y*wa + b.y*wb, a.z*wa + b.z*wb, a.w*wa + b.w*wb);
}
inline Quat dampQ(const Quat& a, const Quat& b, float lambda, float dt) {
    return slerp(a, b, 1.0f - std::exp(-lambda * dt));
}

// Shortest-arc rotation taking vector a to vector b.
inline Quat fromTo(const Vec3& a, const Vec3& b) {
    Vec3 u = normalize(a), v = normalize(b);
    float d = dot(u, v);
    if (d > 0.999999f) return Quat::identity();
    if (d < -0.999999f) {
        Vec3 axis = cross(Vec3(1, 0, 0), u);
        if (lengthSq(axis) < 1e-6f) axis = cross(Vec3(0, 0, 1), u);
        return Quat::axisAngle(axis, PI);
    }
    Vec3 c = cross(u, v);
    return normalize(Quat(c.x, c.y, c.z, 1.0f + d));
}

// Quaternion from an orthonormal basis (matrix rows: local X,Y,Z mapped to world).
inline Quat quatFromBasis(const Vec3& bx, const Vec3& by, const Vec3& bz) {
    float m00 = bx.x, m01 = bx.y, m02 = bx.z;
    float m10 = by.x, m11 = by.y, m12 = by.z;
    float m20 = bz.x, m21 = bz.y, m22 = bz.z;
    float tr = m00 + m11 + m22;
    Quat q;
    if (tr > 0.0f) {
        float s = std::sqrt(tr + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (m12 - m21) / s;
        q.y = (m20 - m02) / s;
        q.z = (m01 - m10) / s;
    } else if (m00 > m11 && m00 > m22) {
        float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        q.w = (m12 - m21) / s;
        q.x = 0.25f * s;
        q.y = (m01 + m10) / s;
        q.z = (m02 + m20) / s;
    } else if (m11 > m22) {
        float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        q.w = (m20 - m02) / s;
        q.x = (m01 + m10) / s;
        q.y = 0.25f * s;
        q.z = (m12 + m21) / s;
    } else {
        float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        q.w = (m01 - m10) / s;
        q.x = (m02 + m20) / s;
        q.y = (m12 + m21) / s;
        q.z = 0.25f * s;
    }
    return normalize(q);
}

// Bone orientation: local -Y axis (bones point down in bind pose) -> dir,
// local +Z pulled toward fwdRef. This is what controls limb twist.
inline Quat boneLook(const Vec3& dir, const Vec3& fwdRef) {
    Vec3 by = normalizeSafe(-dir, Vec3(0, 1, 0));
    Vec3 f  = fwdRef - by * dot(fwdRef, by);
    if (lengthSq(f) < 1e-8f) {
        f = Vec3(0, 0, 1) - by * dot(Vec3(0, 0, 1), by);
        if (lengthSq(f) < 1e-8f) f = Vec3(1, 0, 0) - by * dot(Vec3(1, 0, 0), by);
    }
    Vec3 bz = normalize(f);
    Vec3 bx = cross(by, bz);           // LH: cross(Y,Z) = X
    return quatFromBasis(bx, by, bz);
}

inline float quatYawOf(const Quat& q) {
    Vec3 f = rotate(q, Vec3(0, 0, 1));
    return std::atan2(f.x, f.z);
}

// ---------------------------------------------------------------- Mat4 ------
struct Mat4 {
    float m[4][4];
    Mat4() { setIdentity(); }
    void setIdentity() {
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) m[i][j] = (i == j) ? 1.0f : 0.0f;
    }
    static Mat4 identity() { return Mat4(); }
};

inline Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i][j] = a.m[i][0]*b.m[0][j] + a.m[i][1]*b.m[1][j] +
                        a.m[i][2]*b.m[2][j] + a.m[i][3]*b.m[3][j];
    return r;
}

inline Vec3 transformPoint(const Mat4& a, const Vec3& v) {
    return Vec3(v.x*a.m[0][0] + v.y*a.m[1][0] + v.z*a.m[2][0] + a.m[3][0],
                v.x*a.m[0][1] + v.y*a.m[1][1] + v.z*a.m[2][1] + a.m[3][1],
                v.x*a.m[0][2] + v.y*a.m[1][2] + v.z*a.m[2][2] + a.m[3][2]);
}

inline Mat4 matFromQuatPos(const Quat& q, const Vec3& p) {
    float x = q.x, y = q.y, z = q.z, w = q.w;
    Mat4 r;
    r.m[0][0] = 1 - 2*(y*y + z*z); r.m[0][1] = 2*(x*y + w*z);     r.m[0][2] = 2*(x*z - w*y);     r.m[0][3] = 0;
    r.m[1][0] = 2*(x*y - w*z);     r.m[1][1] = 1 - 2*(x*x + z*z); r.m[1][2] = 2*(y*z + w*x);     r.m[1][3] = 0;
    r.m[2][0] = 2*(x*z + w*y);     r.m[2][1] = 2*(y*z - w*x);     r.m[2][2] = 1 - 2*(x*x + y*y); r.m[2][3] = 0;
    r.m[3][0] = p.x;               r.m[3][1] = p.y;               r.m[3][2] = p.z;               r.m[3][3] = 1;
    return r;
}

inline Mat4 matScale(const Vec3& s) {
    Mat4 r; r.m[0][0] = s.x; r.m[1][1] = s.y; r.m[2][2] = s.z; return r;
}
inline Mat4 matTranslate(const Vec3& p) {
    Mat4 r; r.m[3][0] = p.x; r.m[3][1] = p.y; r.m[3][2] = p.z; return r;
}

// Inverse of a rigid transform (rotation + translation).
inline Mat4 invertRigid(const Quat& q, const Vec3& p) {
    Quat qi = conjugate(q);
    return matFromQuatPos(qi, rotate(qi, -p));
}

inline Mat4 matPerspectiveLH(float fovY, float aspect, float zn, float zf) {
    float h = 1.0f / std::tan(fovY * 0.5f);
    float w = h / aspect;
    Mat4 r;
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) r.m[i][j] = 0.0f;
    r.m[0][0] = w;
    r.m[1][1] = h;
    r.m[2][2] = zf / (zf - zn);
    r.m[2][3] = 1.0f;
    r.m[3][2] = -zn * zf / (zf - zn);
    return r;
}

inline Mat4 matOrthoLH(float w, float h, float zn, float zf) {
    Mat4 r;
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) r.m[i][j] = 0.0f;
    r.m[0][0] = 2.0f / w;
    r.m[1][1] = 2.0f / h;
    r.m[2][2] = 1.0f / (zf - zn);
    r.m[3][2] = -zn / (zf - zn);
    r.m[3][3] = 1.0f;
    return r;
}

inline Mat4 matLookAtLH(const Vec3& eye, const Vec3& at, const Vec3& up) {
    Vec3 zaxis = normalize(at - eye);
    Vec3 xaxis = normalizeSafe(cross(up, zaxis), Vec3(1, 0, 0));
    Vec3 yaxis = cross(zaxis, xaxis);
    Mat4 r;
    r.m[0][0] = xaxis.x; r.m[0][1] = yaxis.x; r.m[0][2] = zaxis.x; r.m[0][3] = 0;
    r.m[1][0] = xaxis.y; r.m[1][1] = yaxis.y; r.m[1][2] = zaxis.y; r.m[1][3] = 0;
    r.m[2][0] = xaxis.z; r.m[2][1] = yaxis.z; r.m[2][2] = zaxis.z; r.m[2][3] = 0;
    r.m[3][0] = -dot(xaxis, eye); r.m[3][1] = -dot(yaxis, eye); r.m[3][2] = -dot(zaxis, eye); r.m[3][3] = 1;
    return r;
}

// ------------------------------------------------------------- Springs ------
// Critically damped springs - the basis of all "alive" secondary motion.
//
// Each step is the exact solution of the spring over dt, not an integration of
// it. The step used to be explicit (vel += a * dt), and that one only holds
// while omega * dt < 0.83: a 5 Hz spring below 38 frames a second overshoots
// its target by more each frame, and in a few seconds of a heavy street it is
// past the end of a float and then NaN, for good. A fist carried that into
// everybody it touched. This form settles at any frequency and any frame rate.
struct Spring1 {
    float value = 0.0f, vel = 0.0f;
    void reset(float v) { value = v; vel = 0.0f; }
    float updateCritical(float target, float freq, float dt) {
        value = target + advance(value - target, freq, dt);
        return value;
    }
    float updateAngle(float target, float freq, float dt) {
        value = wrapPi(target + advance(wrapPi(value - target), freq, dt));
        return value;
    }
private:
    // Takes the distance from the target, returns what is left of it after dt.
    float advance(float x, float freq, float dt) {
        const float omega = TWO_PI * freq;
        const float c = (vel + omega * x) * dt;
        const float decay = std::exp(-omega * dt);
        vel = (vel - omega * c) * decay;
        return (x + c) * decay;
    }
};

struct Spring3 {
    Vec3 value, vel;
    void reset(const Vec3& v) { value = v; vel = Vec3(); }
    Vec3 updateCritical(const Vec3& target, float freq, float dt) {
        const float omega = TWO_PI * freq;
        const Vec3 x = value - target;
        const Vec3 c = (vel + x * omega) * dt;
        const float decay = std::exp(-omega * dt);
        vel = (vel - c * omega) * decay;
        value = target + (x + c) * decay;
        return value;
    }
};

// Cheap deterministic pseudo-noise, used to break up perfect symmetry.
inline float noise1(float t) {
    return std::sin(t * 1.0f) * 0.5f + std::sin(t * 2.37f + 1.3f) * 0.32f +
           std::sin(t * 4.71f + 2.7f) * 0.18f;
}

} // namespace pm
