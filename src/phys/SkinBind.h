// =============================================================================
//  SkinBind.h - a render mesh carried by a lattice (docs/physics/PLAN.md 3.6).
//
//  Every vertex is carried by the four lattice nodes nearest it, of the parts
//  it belongs to (a door by the door's nodes, the shell by the body's). Each
//  node moves it as the node moves and turns it as the node turns:
//
//      p = sum_i w_i (x_i + R_i (p0 - X_i))
//
//  with X_i the node as built, x_i where it is now, R_i the turn of the node's
//  own neighbourhood (its beams in its own part, by the rotation-extraction
//  iteration of Mueller et al. 2016, warm started from the last frame's). A
//  vertex half a metre from the metal - a glTF body that is not the lattice's
//  shape, a bumper bar under the rails - still goes where the metal around it
//  went, turned with it; a hanging door's skin hangs with its four nodes.
//
//  Weights fall to zero as a node stops being one of the four nearest (each is
//  1/(d^2+s^2) less the fifth nearest's), so two neighbouring vertices with
//  different nodes still move together: no seams in a crumple.
//
//  The bind is made once, against the lattice as it left the factory, in the
//  car's own space (+Z forward, origin at the centre of mass): the space
//  CarBody builds its meshes in. Skinning runs on the CPU and only while the
//  lattice moves: a car asleep is drawn from the vertices its last crash left.
//
//  A part that comes off goes on being drawn by its own nodes, wherever they
//  went: once beams have torn, dropTorn() has the rig stop asking the far side
//  of them which way a node has turned.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "Soft.h"
#if defined(_M_X64) || defined(__SSE2__)
#include <emmintrin.h>
#define PM_SKIN_SSE 1
#endif

namespace pm {

struct SkinBind {
    uint16_t n[4] = { 0, 0, 0, 0 };   // its nodes
    float    w[4] = { 0, 0, 0, 0 };   // and how much each carries it; they sum to 1
    float    reach = 0.0f;             // metres to its nearest node
};

// Where a node takes a point p of the car as built: o + x p.x + y p.y + z p.z.
struct SkinFrame {
    Vec3 x = Vec3(1, 0, 0);
    float buckle = 0.0f;                  // skinBuckle there
    Vec3 y = Vec3(0, 1, 0);
    float pad0 = 0.0f;                    // each row four floats, to be read as one
    Vec3 z = Vec3(0, 0, 1);
    float pad1 = 0.0f;
    Vec3 o;
    float pad2 = 0.0f;
};

inline float skinInvSqrt(float x) {
#ifdef PM_SKIN_SSE
    const float r = _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(x)));   // twelve bits, and once more round
    return r * (1.5f - 0.5f * x * r * r);
#else
    return 1.0f / std::sqrt(x);
#endif
}

// The four frames of a vertex by their weights.
inline SkinFrame skinFrame(const SkinBind& s, const SkinFrame* at) {
    SkinFrame f;
    f.x = f.y = f.z = Vec3();
    for (int k = 0; k < 4; ++k) {
        const float w = s.w[k];
        const SkinFrame& j = at[s.n[k]];
        f.x += j.x * w; f.y += j.y * w; f.z += j.z * w; f.o += j.o * w;
        f.buckle += j.buckle * w;
    }
    return f;
}

// What turns each node: its neighbours along beams within its own part (or
// all its beams, for a node with too few there), and the turn last found.
// Where even those do not tell - a bumper torn off, three nodes in a row -
// the nodes of the piece turn as one, and their roll about that row is only
// carried along. It is not read off how far the row is from straight: the
// first dent would turn the bumper over.
struct SkinRig {
    std::vector<Vec3> rest;          // nodes as built, car space
    std::vector<int>  start, from, to;   // node i is turned as the lines from[k] -> to[k], k in start[i] .. start[i+1]
    std::vector<int>  as;            // the node it turns with: itself, but for those pieces
    std::vector<Vec3> row;           // of such a piece, at its first node; zero for the rest
    std::vector<Quat> q;             // each node's turn
    std::vector<uint8_t> torn;       // by beam: no longer says anything
    std::vector<SkinFrame> at;       // and with where it is, for the vertices
    std::vector<float> bent;         // how far the metal at each has been squeezed, stretched or folded, as a share
};

// Sheet metal pushed together does not thin, it buckles: flat facets with sharp
// creases between them. Which way a point of a car as built goes when it does:
// the same for all that is there, so a panel's two faces stay together.
Vec3 skinCrease(const Vec3& p);
// ... and how far, metres, at a place squeezed by `bent`. Bending a panel
// within what springs back leaves no crease.
inline float skinBuckle(float bent) { const float t = saturate((bent - 0.08f) / 0.22f); return 0.028f * t * (2.0f - t); }
inline float skinBent(const SkinBind& s, const SkinRig& rig) {
    float b = 0.0f;
    for (int k = 0; k < 4; ++k) b += s.w[k] * rig.bent[s.n[k]];
    return b;
}

void buildSkinRig(const SoftBody& b, const std::vector<Vec3>& rest, SkinRig& rig);
// Beams have torn since: neighbours across them no longer count. The turns
// found so far are kept. A part cut out of the lattice (SoftBody::cutOut) has
// every beam there broken, its own too, and goes on holding its shape in a
// body of its own. `home` says which one each node is in: a beam between two
// nodes that left together counts for as long as it did when they left.
void dropTorn(const SoftBody& b, SkinRig& rig, const std::vector<int>* home = nullptr);
// Each node's turn, with the nodes now at `x` (car space).
void updateSkinRig(SkinRig& rig, const std::vector<Vec3>& x);

// The lattice's nodes of the given groups (negative entries are ignored).
std::vector<int> skinNodes(const SoftBody& b, const std::vector<int>& groups);

// Binds a vertex at `p` (the space `rig.rest` is in) to the nearest of `nodes`.
SkinBind bindVertex(const SkinRig& rig, const std::vector<int>& nodes, const Vec3& p);

// Normals off the triangles of a mesh, summed per vertex (it faces its
// normals, so a triangle's cross product points out), made unit; zero where
// there is no area to speak of: a slab's rim, a fan's centre.
template <class V>
void surfaceNormals(const std::vector<V>& v, const std::vector<uint32_t>& idx, std::vector<Vec3>& out) {
    out.assign(v.size(), Vec3());
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        const uint32_t a = idx[t], b = idx[t + 1], c = idx[t + 2];
        const Vec3 g = cross(v[b].pos - v[a].pos, v[c].pos - v[a].pos);
        out[a] += g; out[b] += g; out[c] += g;
    }
    for (Vec3& n : out) { const float a = lengthSq(n); n = a < 1.0e-12f ? Vec3() : n * skinInvSqrt(a); }
}

// A whole mesh as the lattice holds it since the rig's last update; `n0` its
// surfaceNormals as built. A normal is the one the
// mesh was made with, turned, plus whatever the bending did to the surface
// since: a part carried whole keeps its own normals exactly, a crease shades
// as a crease. The tangent turns along and stays square to it and a unit long:
// the shader reads the scale of the picture off its length. With `crease`
// (skinCrease of each vertex) it is sheet metal, and buckles.
template <class V>
void skinMesh(const std::vector<V>& v0, const std::vector<uint32_t>& idx, const std::vector<SkinBind>& binds,
              const std::vector<Vec3>& n0, const SkinRig& rig, std::vector<V>& out, const std::vector<Vec3>* crease = nullptr) {
    const size_t n = v0.size();
    out.resize(n);
#ifdef PM_SKIN_SSE
    // The same as below, three numbers at a time.
    struct alignas(16) Four { float v[4]; };
    static thread_local std::vector<Four> at, turned, n1, along;
    at.resize(n);
    turned.resize(n);
    along.resize(n);
    n1.assign(n, Four{});
    auto dots = [](__m128 p, __m128 q) {
        const __m128 m = _mm_mul_ps(p, q), t = _mm_add_ps(m, _mm_movehl_ps(m, m));
        return _mm_cvtss_f32(_mm_add_ss(t, _mm_shuffle_ps(t, t, 1)));       // the fourth number is nought in one of them
    };
    const __m128 three = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0));
    for (size_t i = 0; i < n; ++i) {
        const SkinBind& s = binds[i];
        const float* f = &rig.at[0].x.x;
        const float *j0 = f + 16 * s.n[0], *j1 = f + 16 * s.n[1], *j2 = f + 16 * s.n[2], *j3 = f + 16 * s.n[3];
        const __m128 w0 = _mm_set1_ps(s.w[0]), w1 = _mm_set1_ps(s.w[1]), w2 = _mm_set1_ps(s.w[2]), w3 = _mm_set1_ps(s.w[3]);
        auto row = [&](int c) {
            return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_loadu_ps(j0 + c), w0), _mm_mul_ps(_mm_loadu_ps(j1 + c), w1)),
                              _mm_add_ps(_mm_mul_ps(_mm_loadu_ps(j2 + c), w2), _mm_mul_ps(_mm_loadu_ps(j3 + c), w3)));
        };
        const __m128 X0 = row(0), X = _mm_and_ps(X0, three), Y = row(4), Z = row(8), O = row(12);
        auto turn = [&](float x, float y, float z) {
            return _mm_add_ps(_mm_add_ps(_mm_mul_ps(X, _mm_set1_ps(x)), _mm_mul_ps(Y, _mm_set1_ps(y))), _mm_mul_ps(Z, _mm_set1_ps(z)));
        };
        const V& v = v0[i];
        out[i] = v;
        Vec3 p = v.pos;
        if (crease) p += (*crease)[i] * _mm_cvtss_f32(_mm_shuffle_ps(X0, X0, 3));
        _mm_store_ps(at[i].v, _mm_add_ps(O, turn(p.x, p.y, p.z)));
        out[i].pos = Vec3(at[i].v[0], at[i].v[1], at[i].v[2]);
        const __m128 was = turn(v.nrm.x, v.nrm.y, v.nrm.z);
        const float l2 = dots(was, was), one = l2 > 1.0e-8f ? skinInvSqrt(l2) : 0.0f;
        const __m128 k = _mm_set1_ps(one);
        if (one > 0.0f) {
            alignas(16) float m[4];
            _mm_store_ps(m, _mm_mul_ps(was, k));
            out[i].nrm = Vec3(m[0], m[1], m[2]);
        }
        _mm_store_ps(turned[i].v, _mm_mul_ps(turn(n0[i].x, n0[i].y, n0[i].z), k));
        _mm_store_ps(along[i].v, turn((float)v.tan[0], (float)v.tan[1], (float)v.tan[2]));
    }
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        float *a = n1[idx[t]].v, *b = n1[idx[t + 1]].v, *c = n1[idx[t + 2]].v;
        const __m128 o = _mm_load_ps(at[idx[t]].v), e = _mm_sub_ps(_mm_load_ps(at[idx[t + 1]].v), o), f = _mm_sub_ps(_mm_load_ps(at[idx[t + 2]].v), o);
        const __m128 z = _mm_sub_ps(_mm_mul_ps(e, _mm_shuffle_ps(f, f, _MM_SHUFFLE(3, 0, 2, 1))), _mm_mul_ps(_mm_shuffle_ps(e, e, _MM_SHUFFLE(3, 0, 2, 1)), f));
        const __m128 g = _mm_shuffle_ps(z, z, _MM_SHUFFLE(3, 0, 2, 1));
        _mm_store_ps(a, _mm_add_ps(_mm_load_ps(a), g));
        _mm_store_ps(b, _mm_add_ps(_mm_load_ps(b), g));
        _mm_store_ps(c, _mm_add_ps(_mm_load_ps(c), g));
    }
    for (size_t i = 0; i < n; ++i) {
        __m128 m = _mm_setr_ps(out[i].nrm.x, out[i].nrm.y, out[i].nrm.z, 0.0f);
        const __m128 s = _mm_load_ps(n1[i].v);
        const float a = dots(s, s);
        if (a >= 1.0e-12f && lengthSq(n0[i]) != 0.0f) {
            const __m128 c = _mm_sub_ps(_mm_add_ps(m, _mm_mul_ps(s, _mm_set1_ps(skinInvSqrt(a)))), _mm_load_ps(turned[i].v));
            const float m2 = dots(c, c);
            if (m2 > 1.0e-10f) {
                m = _mm_mul_ps(c, _mm_set1_ps(skinInvSqrt(m2)));
                alignas(16) float to[4];
                _mm_store_ps(to, m);
                out[i].nrm = Vec3(to[0], to[1], to[2]);
            }
        }
        const __m128 g = _mm_load_ps(along[i].v), t = _mm_sub_ps(g, _mm_mul_ps(m, _mm_set1_ps(dots(m, g))));
        const float l2 = dots(t, t);
        if (l2 < 1.0f) continue;
        __m128i c = _mm_cvtps_epi32(_mm_mul_ps(t, _mm_set1_ps(127.0f * skinInvSqrt(l2))));
        c = _mm_packs_epi16(_mm_packs_epi32(c, c), c);
        const int four = _mm_cvtsi128_si32(c);
        for (int k = 0; k < 3; ++k) out[i].tan[k] = (int8_t)(four >> (8 * k));
    }
#else
    static thread_local std::vector<Vec3> turned, n1, along;     // n0 as the nodes turned it; the tangent
    turned.resize(n);
    along.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const SkinFrame f = skinFrame(binds[i], rig.at.data());
        out[i] = v0[i];
        Vec3 p = v0[i].pos;
        const Vec3& m = v0[i].nrm;
        if (crease) p += (*crease)[i] * f.buckle;
        out[i].pos = f.o + f.x * p.x + f.y * p.y + f.z * p.z;
        // Nodes turned apart give a frame that is a little short.
        const Vec3 was = f.x * m.x + f.y * m.y + f.z * m.z;
        const float l2 = lengthSq(was), one = l2 > 1.0e-8f ? skinInvSqrt(l2) : 0.0f;
        out[i].nrm = one > 0.0f ? was * one : m;
        turned[i] = (f.x * n0[i].x + f.y * n0[i].y + f.z * n0[i].z) * one;
        along[i] = f.x * (float)v0[i].tan[0] + f.y * (float)v0[i].tan[1] + f.z * (float)v0[i].tan[2];
    }
    surfaceNormals(out, idx, n1);
    for (size_t i = 0; i < n; ++i) {
        if (lengthSq(n0[i]) != 0.0f && lengthSq(n1[i]) != 0.0f) {
            const Vec3 m = out[i].nrm + n1[i] - turned[i];
            const float m2 = lengthSq(m);
            if (m2 > 1.0e-10f) out[i].nrm = m * skinInvSqrt(m2);
        }
        const Vec3 t = along[i] - out[i].nrm * dot(out[i].nrm, along[i]);
        const float l2 = lengthSq(t);
        if (l2 < 1.0f) continue;
        const float k = 127.0f * skinInvSqrt(l2);
        for (int a = 0; a < 3; ++a) {
            const float c = k * (a == 0 ? t.x : a == 1 ? t.y : t.z);
            out[i].tan[a] = (int8_t)(c + (c < 0.0f ? -0.5f : 0.5f));
        }
    }
#endif
}

} // namespace pm
