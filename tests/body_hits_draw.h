// =============================================================================
//  body_hits_draw.h - contact sheets without a window or a GPU (header only).
//
//  A movement is judged by looking at it, and at the moment several builds of
//  this tree run side by side, so the pictures here are drawn on the CPU: a
//  small z-buffered rasteriser, the game's own body mesh skinned to the pose,
//  boxes for a car or a wall, a flat shadow so that contact with the ground can
//  be seen, and a PNG written straight from memory. Two samples a pixel each
//  way. One frame of a person is about two milliseconds.
//
//    Sheet s(6, 2, 300, 380);
//    s.begin(i, "0.12S");  s.camera(eye, at, fov);  s.ground(0);
//    s.body(mesh, rig, pose);  s.box(c, half, q, colour);
//    s.save("hits_stomach.png");
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/core/Math.h"
#include "../src/anim/Skeleton.h"
#include "../src/render/MeshBuilder.h"

namespace pm {

class Sheet {
public:
    Sheet(int cols, int rows, int cw, int ch)
        : m_cols(cols), m_rows(rows), m_cw(cw), m_ch(ch), W(cols * cw * 2), H(rows * ch * 2),
          m_px((size_t)W * H, Vec3(0.74f, 0.78f, 0.82f)), m_z((size_t)W * H, 1.0e9f) {}

    void begin(int cell, const char* label) {
        m_x0 = (cell % m_cols) * m_cw * 2; m_y0 = (cell / m_cols) * m_ch * 2;
        m_label[0] = 0;
        std::snprintf(m_label, sizeof(m_label), "%s", label ? label : "");
        for (int y = 0; y < m_ch * 2; ++y)
            for (int x = 0; x < m_cw * 2; ++x) {
                const float t = (float)y / (float)(m_ch * 2);
                m_px[at(m_x0 + x, m_y0 + y)] = lerp(Vec3(0.66f, 0.73f, 0.81f), Vec3(0.84f, 0.86f, 0.87f), t);
                m_z[at(m_x0 + x, m_y0 + y)] = 1.0e9f;
            }
        m_texts.push_back({ m_x0, m_y0, m_label });
    }
    void camera(const Vec3& eye, const Vec3& look, float fov = 0.62f) {
        m_eye = eye;
        m_f = normalize(look - eye);
        m_r = normalizeSafe(cross(Vec3(0, 1, 0), m_f), Vec3(1, 0, 0));
        m_u = cross(m_f, m_r);
        m_s = (float)m_ch / std::tan(fov * 0.5f);
    }
    // A checked floor, one metre a square, `r` metres round the point looked at.
    void ground(float y, const Vec3& mid, float r = 6.0f) {
        m_groundY = y;
        const int n = (int)(r * 2.0f);
        const float ox = std::floor(mid.x), oz = std::floor(mid.z);
        for (int i = -n; i < n; ++i)
            for (int k = -n; k < n; ++k) {
                const float x = ox + 0.5f * (float)i, z = oz + 0.5f * (float)k;
                const int cx = (int)std::floor(x + 1.0e-3f), cz = (int)std::floor(z + 1.0e-3f);
                const Vec3 c = ((cx + cz) & 1) ? Vec3(0.50f, 0.51f, 0.50f) : Vec3(0.57f, 0.58f, 0.56f);
                const Vec3 a(x, y, z), b(x + 0.5f, y, z), d(x + 0.5f, y, z + 0.5f), e(x, y, z + 0.5f);
                tri(a, d, b, c, c, c, 0.0f);
                tri(a, e, d, c, c, c, 0.0f);
            }
    }
    // The body mesh as the game skins it (one mesh, scaled onto this rig).
    void body(const SkinMeshData& m, const HumanRig& meshRig, const HumanRig& rig, const Pose& pose,
              bool shadow = true, const Vec3& tint = Vec3(1, 1, 1)) {
        std::vector<Mat4> bones;
        pose.skinningMatrices(meshRig.skel, rig.scale / meshRig.scale, bones);
        m_v.resize(m.verts.size());
        m_n.resize(m.verts.size());
        for (size_t i = 0; i < m.verts.size(); ++i) {
            const SkinVertex& v = m.verts[i];
            Vec3 p, n;
            for (int k = 0; k < 4; ++k) {
                if (!v.weight[k]) continue;
                const float w = (float)v.weight[k] * (1.0f / 255.0f);
                const Mat4& b = bones[std::min((size_t)v.bone[k], bones.size() - 1)];
                p += transformPoint(b, v.pos) * w;
                n += Vec3(v.nrm.x * b.m[0][0] + v.nrm.y * b.m[1][0] + v.nrm.z * b.m[2][0],
                          v.nrm.x * b.m[0][1] + v.nrm.y * b.m[1][1] + v.nrm.z * b.m[2][1],
                          v.nrm.x * b.m[0][2] + v.nrm.y * b.m[1][2] + v.nrm.z * b.m[2][2]) * w;
            }
            m_v[i] = p; m_n[i] = normalizeSafe(n, Vec3(0, 1, 0));
        }
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const uint32_t a = m.idx[i], b = m.idx[i + 1], c = m.idx[i + 2];
            tri(m_v[a], m_v[b], m_v[c], lit(m.verts[a].col * tint, m_n[a]), lit(m.verts[b].col * tint, m_n[b]),
                lit(m.verts[c].col * tint, m_n[c]), 0.0f);
            if (shadow) shade(m_v[a], m_v[b], m_v[c]);
        }
    }
    void box(const Vec3& c, const Vec3& h, const Quat& q, const Vec3& col, bool shadow = true) {
        Vec3 p[8];
        for (int i = 0; i < 8; ++i)
            p[i] = c + rotate(q, Vec3(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z));
        static const int f[6][4] = { {0,2,6,4}, {1,5,7,3}, {0,4,5,1}, {2,3,7,6}, {0,1,3,2}, {4,6,7,5} };
        static const Vec3 nn[6] = { Vec3(-1,0,0), Vec3(1,0,0), Vec3(0,-1,0), Vec3(0,1,0), Vec3(0,0,-1), Vec3(0,0,1) };
        for (int k = 0; k < 6; ++k) {
            const Vec3 l = lit(col, rotate(q, nn[k]));
            tri(p[f[k][0]], p[f[k][1]], p[f[k][2]], l, l, l, 0.0f);
            tri(p[f[k][0]], p[f[k][2]], p[f[k][3]], l, l, l, 0.0f);
            if (shadow) { shade(p[f[k][0]], p[f[k][1]], p[f[k][2]]); shade(p[f[k][0]], p[f[k][2]], p[f[k][3]]); }
        }
    }
    // A thin rod, for the way a blow came.
    void rod(const Vec3& a, const Vec3& b, float r, const Vec3& col) {
        const Vec3 d = b - a;
        const float l = length(d);
        if (l < 1.0e-4f) return;
        box((a + b) * 0.5f, Vec3(r, l * 0.5f, r), fromTo(Vec3(0, 1, 0), d), col, false);
    }
    void dot3(const Vec3& p, float r, const Vec3& col) { box(p, Vec3(r, r, r), Quat::identity(), col, false); }

    bool save(const char* path) {
        std::vector<uint8_t> raw;
        const int w = W / 2, h = H / 2;
        raw.reserve((size_t)(w * 3 + 1) * h);
        std::vector<uint8_t> img((size_t)w * h * 3);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const Vec3 c = (m_px[at(x * 2, y * 2)] + m_px[at(x * 2 + 1, y * 2)] +
                                m_px[at(x * 2, y * 2 + 1)] + m_px[at(x * 2 + 1, y * 2 + 1)]) * 0.25f;
                const float v[3] = { c.x, c.y, c.z };
                for (int k = 0; k < 3; ++k) img[(size_t)(y * w + x) * 3 + k] = (uint8_t)(255.0f * saturate(v[k]) + 0.5f);
            }
        for (const Text& t : m_texts) write(img, w, h, t.x / 2 + 5, t.y / 2 + 5, t.s.c_str());
        for (int y = 0; y < h; ++y)                         // thin frames between the cells
            for (int x = 0; x < w; ++x)
                if (x % m_cw == 0 || y % m_ch == 0) for (int k = 0; k < 3; ++k) img[(size_t)(y * w + x) * 3 + k] = 60;
        for (int y = 0; y < h; ++y) {
            raw.push_back(1);                               // filter: sub
            for (int x = 0; x < w * 3; ++x) {
                const uint8_t l = x >= 3 ? img[(size_t)y * w * 3 + x - 3] : (uint8_t)0;
                raw.push_back((uint8_t)(img[(size_t)y * w * 3 + x] - l));
            }
        }
        return png(path, w, h, raw);
    }

private:
    struct Text { int x, y; std::string s; };
    size_t at(int x, int y) const { return (size_t)y * W + x; }

    static Vec3 lit(const Vec3& c, const Vec3& n) {
        const Vec3 sun = normalize(Vec3(0.45f, 0.80f, -0.42f));
        const float d = std::max(dot(n, sun), 0.0f);
        const float sky = 0.5f + 0.5f * n.y;
        const Vec3 l = Vec3(1.00f, 0.95f, 0.86f) * (0.95f * d) + Vec3(0.40f, 0.46f, 0.55f) * (0.45f + 0.55f * sky);
        const Vec3 o = c * l;
        return Vec3(std::sqrt(saturate(o.x)), std::sqrt(saturate(o.y)), std::sqrt(saturate(o.z)));
    }
    void shade(const Vec3& a, const Vec3& b, const Vec3& c) {
        const Vec3 s(-0.45f / 0.80f, -1.0f, 0.42f / 0.80f);
        const auto drop = [&](const Vec3& p) {
            const float h = std::max(p.y - m_groundY, 0.0f);
            return Vec3(p.x + s.x * h, m_groundY + 0.002f, p.z + s.z * h);
        };
        const Vec3 k(0.33f, 0.34f, 0.35f);
        const Vec3 A = drop(a), B = drop(b), C = drop(c);
        tri(A, B, C, k, k, k, 0.0f);
    }
    void tri(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& ca, const Vec3& cb, const Vec3& cc, float bias) {
        Vec3 s[3];
        const Vec3* p[3] = { &a, &b, &c };
        for (int i = 0; i < 3; ++i) {
            const Vec3 d = *p[i] - m_eye;
            const float z = dot(d, m_f);
            if (z < 0.05f) return;
            s[i] = Vec3((float)m_cw + dot(d, m_r) / z * m_s, (float)m_ch - dot(d, m_u) / z * m_s, z + bias);
        }
        const float area = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[1].y - s[0].y) * (s[2].x - s[0].x);
        if (std::fabs(area) < 1.0e-6f) return;
        const int x0 = std::max((int)std::floor(std::min({ s[0].x, s[1].x, s[2].x })), 0);
        const int x1 = std::min((int)std::ceil(std::max({ s[0].x, s[1].x, s[2].x })), m_cw * 2 - 1);
        const int y0 = std::max((int)std::floor(std::min({ s[0].y, s[1].y, s[2].y })), 0);
        const int y1 = std::min((int)std::ceil(std::max({ s[0].y, s[1].y, s[2].y })), m_ch * 2 - 1);
        const float inv = 1.0f / area;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float px = (float)x + 0.5f, py = (float)y + 0.5f;
                const float w0 = ((s[1].x - px) * (s[2].y - py) - (s[1].y - py) * (s[2].x - px)) * inv;
                const float w1 = ((s[2].x - px) * (s[0].y - py) - (s[2].y - py) * (s[0].x - px)) * inv;
                const float w2 = 1.0f - w0 - w1;
                if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
                const float z = 1.0f / (w0 / s[0].z + w1 / s[1].z + w2 / s[2].z);
                const size_t i = at(m_x0 + x, m_y0 + y);
                if (z >= m_z[i]) continue;
                m_z[i] = z;
                m_px[i] = ca * w0 + cb * w1 + cc * w2;
            }
    }

    // ---- letters, three by five --------------------------------------------
    static const char* glyph(char c) {
        switch (c) {
        case '0': return "111101101101111";
        case '1': return "010110010010111"; case '2': return "111001111100111";
        case '3': return "111001111001111"; case '4': return "101101111001001";
        case '5': return "111100111001111"; case '6': return "111100111101111";
        case '7': return "111001010010010"; case '8': return "111101111101111";
        case '9': return "111101111001111"; case '.': return "000000000000010";
        case '-': return "000000111000000"; case '+': return "000010111010000";
        case 'A': return "010101111101101"; case 'B': return "110101110101110";
        case 'C': return "011100100100011"; case 'D': return "110101101101110";
        case 'E': return "111100110100111"; case 'F': return "111100110100100";
        case 'G': return "011100101101011"; case 'H': return "101101111101101";
        case 'I': return "111010010010111"; case 'J': return "001001001101010";
        case 'K': return "101101110101101"; case 'L': return "100100100100111";
        case 'M': return "101111111101101"; case 'N': return "110101101101101";
        case 'O': return "010101101101010"; case 'P': return "110101110100100";
        case 'Q': return "010101101010001"; case 'R': return "110101110101101";
        case 'S': return "011100010001110"; case 'T': return "111010010010010";
        case 'U': return "101101101101111"; case 'V': return "101101101101010";
        case 'W': return "101101111111101"; case 'X': return "101101010101101";
        case 'Y': return "101101010010010"; case 'Z': return "111001010100111";
        case '/': return "001001010100100"; case ':': return "000010000010000";
        default: return "000000000000000";
        }
    }
    static void write(std::vector<uint8_t>& img, int w, int h, int x, int y, const char* s) {
        for (; *s; ++s, x += 8) {
            char c = *s;
            if (c >= 'a' && c <= 'z') c = (char)(c - 32);
            const char* g = glyph(c);
            for (int j = 0; j < 10; ++j)
                for (int i = 0; i < 6; ++i) {
                    if (g[(j / 2) * 3 + i / 2] != '1') continue;
                    const int X = x + i, Y = y + j;
                    if (X < 0 || Y < 0 || X >= w || Y >= h) continue;
                    for (int k = 0; k < 3; ++k) img[(size_t)(Y * w + X) * 3 + k] = 15;
                }
        }
    }

    // ---- png: fixed Huffman codes and runs, which is enough for flat floors --
    struct Bits {
        std::vector<uint8_t> out; uint32_t acc = 0; int n = 0;
        void put(uint32_t v, int bits) { acc |= v << n; n += bits; while (n >= 8) { out.push_back((uint8_t)acc); acc >>= 8; n -= 8; } }
        void code(uint32_t v, int bits) { uint32_t r = 0; for (int i = 0; i < bits; ++i) r |= ((v >> i) & 1u) << (bits - 1 - i); put(r, bits); }
        void flush() { if (n > 0) { out.push_back((uint8_t)acc); acc = 0; n = 0; } }
    };
    static void lit8(Bits& b, int v) {
        if (v < 144) b.code((uint32_t)(0x30 + v), 8);
        else if (v < 256) b.code((uint32_t)(0x190 + v - 144), 9);
        else if (v < 280) b.code((uint32_t)(v - 256), 7);
        else b.code((uint32_t)(0xC0 + v - 280), 8);
    }
    static uint32_t crc(const uint8_t* p, size_t n, uint32_t c) {
        for (size_t i = 0; i < n; ++i) { c ^= p[i]; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); }
        return c;
    }
    static bool png(const char* path, int w, int h, const std::vector<uint8_t>& raw) {
        Bits b;
        b.out.push_back(0x78); b.out.push_back(0x01);
        b.put(1, 1); b.put(1, 2);
        static const int base[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
        static const int extra[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
        for (size_t i = 0; i < raw.size();) {
            size_t run = 0;
            if (i > 0) while (run < 258 && i + run < raw.size() && raw[i + run] == raw[i - 1]) ++run;
            if (run >= 4) {
                int k = 28;
                while (base[k] > (int)run) --k;
                lit8(b, 257 + k);
                b.put((uint32_t)((int)run - base[k]), extra[k]);
                b.code(0, 5);                               // one byte back
                i += run;
            } else { lit8(b, raw[i]); ++i; }
        }
        lit8(b, 256);
        b.flush();
        uint32_t s1 = 1, s2 = 0;
        for (uint8_t v : raw) { s1 = (s1 + v) % 65521u; s2 = (s2 + s1) % 65521u; }
        for (int k = 3; k >= 0; --k) b.out.push_back((uint8_t)((((s2 << 16) | s1) >> (8 * k)) & 255u));

        FILE* f = nullptr;
#ifdef _MSC_VER
        if (fopen_s(&f, path, "wb") != 0) f = nullptr;
#else
        f = std::fopen(path, "wb");
#endif
        if (!f) return false;
        const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
        std::fwrite(sig, 1, 8, f);
        const auto chunk = [&](const char* type, const std::vector<uint8_t>& d) {
            std::vector<uint8_t> c(type, type + 4);
            c.insert(c.end(), d.begin(), d.end());
            const uint32_t n = (uint32_t)d.size(), k = ~crc(c.data(), c.size(), 0xFFFFFFFFu);
            const uint8_t L[4] = { (uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n };
            const uint8_t K[4] = { (uint8_t)(k >> 24), (uint8_t)(k >> 16), (uint8_t)(k >> 8), (uint8_t)k };
            std::fwrite(L, 1, 4, f); std::fwrite(c.data(), 1, c.size(), f); std::fwrite(K, 1, 4, f);
        };
        std::vector<uint8_t> hd = { (uint8_t)(w >> 24), (uint8_t)(w >> 16), (uint8_t)(w >> 8), (uint8_t)w,
                                    (uint8_t)(h >> 24), (uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h, 8, 2, 0, 0, 0 };
        chunk("IHDR", hd);
        chunk("IDAT", b.out);
        chunk("IEND", {});
        std::fclose(f);
        return true;
    }

    int m_cols, m_rows, m_cw, m_ch, W, H;
    std::vector<Vec3> m_px;
    std::vector<float> m_z;
    std::vector<Vec3> m_v, m_n;
    std::vector<Text> m_texts;
    char m_label[48] = {};
    int m_x0 = 0, m_y0 = 0;
    Vec3 m_eye, m_f = Vec3(0, 0, 1), m_r = Vec3(1, 0, 0), m_u = Vec3(0, 1, 0);
    float m_s = 1.0f, m_groundY = 0.0f;
};

} // namespace pm
