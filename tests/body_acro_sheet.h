// =============================================================================
//  body_acro_sheet.h - contact sheets without a window (header only).
//
//  A move is judged by its frames side by side, and a dozen frames from a real
//  renderer means a dozen screenshots, a window and a free GPU. This draws the
//  same skinned body on the processor: a z buffer, one light, a flat shadow on
//  the ground so that contact can be read, and a time stamp in the corner.
//  Twelve frames of the 16 000 triangle body take a fraction of a second, come
//  out as one PNG, and are the same picture on every run.
//
//  It is for looking at poses. How the game itself looks is another test's job.
// =============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "../src/core/Math.h"
#include "../src/anim/Skeleton.h"
#include "../src/render/MeshBuilder.h"

namespace pm {

struct SheetCam {
    Vec3  at = Vec3(0, 0.8f, 0);
    float yaw = HALF_PI;       // where the camera stands around `at`; 90 deg = looks along -X
    float pitch = 0.12f;
    float dist = 4.2f;
    float fov = 38.0f * DEG2RAD;
};

class Sheet {
public:
    Sheet(int cols, int rows, int cw = 420, int ch = 340)
        : m_cols(cols), m_rows(rows), m_cw(cw), m_ch(ch),
          m_px((size_t)(cols * cw * rows * ch * 3), 40), m_z((size_t)(cw * ch), 1.0e9f) {}

    // Starts a cell; everything drawn until the next call lands in it.
    void cell(int i, const SheetCam& c) {
        m_x0 = (i % m_cols) * m_cw;
        m_y0 = (i / m_cols) * m_ch;
        const Vec3 off(std::sin(c.yaw) * std::cos(c.pitch), std::sin(c.pitch), std::cos(c.yaw) * std::cos(c.pitch));
        m_eye = c.at + off * c.dist;
        m_f = normalize(c.at - m_eye);
        m_r = normalize(cross(Vec3(0, 1, 0), m_f));
        m_u = cross(m_f, m_r);
        m_focal = 0.5f * (float)m_ch / std::tan(c.fov * 0.5f);
        std::fill(m_z.begin(), m_z.end(), 1.0e9f);
        for (int y = 0; y < m_ch; ++y)
            for (int x = 0; x < m_cw; ++x) {
                const float t = (float)y / (float)m_ch;
                const bool edge = x == 0 || y == 0;
                put(x, y, edge ? Vec3(0.1f, 0.1f, 0.1f) : lerp(Vec3(0.66f, 0.74f, 0.84f), Vec3(0.84f, 0.87f, 0.90f), t));
            }
    }

    using HeightFn = std::function<float(float, float)>;
    void setGround(HeightFn fn) { m_ground = std::move(fn); }
    float groundAt(float x, float z) const { return m_ground ? m_ground(x, z) : 0.0f; }

    // A checked ground around a point: 0.5 m squares, so travel can be read.
    void ground(const Vec3& around, float half = 4.0f) {
        const float s = 0.125f;
        const int n = (int)(half / s);
        const float cx = std::floor(around.x) , cz = std::floor(around.z);
        for (int i = -n; i < n; ++i)
            for (int j = -n; j < n; ++j) {
                const float x0 = cx + (float)i * s, z0 = cz + (float)j * s;
                const Vec3 a(x0, groundAt(x0, z0), z0), b(x0 + s, groundAt(x0 + s, z0), z0);
                const Vec3 c(x0, groundAt(x0, z0 + s), z0 + s), d(x0 + s, groundAt(x0 + s, z0 + s), z0 + s);
                const bool odd = (((int)std::floor(x0 * 2.0f + 0.01f) + (int)std::floor(z0 * 2.0f + 0.01f)) & 1) != 0;
                const Vec3 col = odd ? Vec3(0.46f, 0.48f, 0.44f) : Vec3(0.55f, 0.57f, 0.52f);
                tri(a, c, b, col, true);
                tri(b, c, d, col, true);
            }
    }

    void box(const Vec3& c, const Vec3& h, float yaw, const Vec3& col) {
        const Quat q = Quat::rotY(yaw);
        auto P = [&](float x, float y, float z) { return c + rotate(q, Vec3(x * h.x, y * h.y, z * h.z)); };
        const int f[6][4][3] = {
            { { 1,-1,-1 }, { 1, 1,-1 }, { 1, 1, 1 }, { 1,-1, 1 } }, { {-1,-1, 1 }, {-1, 1, 1 }, {-1, 1,-1 }, {-1,-1,-1 } },
            { {-1, 1,-1 }, {-1, 1, 1 }, { 1, 1, 1 }, { 1, 1,-1 } }, { {-1,-1, 1 }, {-1,-1,-1 }, { 1,-1,-1 }, { 1,-1, 1 } },
            { { 1,-1, 1 }, { 1, 1, 1 }, {-1, 1, 1 }, {-1,-1, 1 } }, { {-1,-1,-1 }, {-1, 1,-1 }, { 1, 1,-1 }, { 1,-1,-1 } } };
        for (const auto& q4 : f) {
            Vec3 p[4];
            for (int k = 0; k < 4; ++k) p[k] = P((float)q4[k][0], (float)q4[k][1], (float)q4[k][2]);
            tri(p[0], p[1], p[2], col, true);
            tri(p[0], p[2], p[3], col, true);
        }
    }

    // The body, skinned the way the game does it for a person of any height.
    void body(const SkinMeshData& mesh, const HumanRig& meshRig, const Pose& pose, float scale,
              const Vec3& tint = Vec3(1, 1, 1)) {
        std::vector<Mat4> mats;
        pose.skinningMatrices(meshRig.skel, scale, mats);
        m_v.resize(mesh.verts.size());
        for (size_t i = 0; i < mesh.verts.size(); ++i) m_v[i] = skin(mesh.verts[i], mats);
        const Vec3 L = light();
        for (size_t i = 0; i + 2 < mesh.idx.size(); i += 3) {
            const Vec3 &a = m_v[mesh.idx[i]], &b = m_v[mesh.idx[i + 1]], &c = m_v[mesh.idx[i + 2]];
            const Vec3 col = mesh.verts[mesh.idx[i]].col * tint;
            tri(a, b, c, col, true);
            // The shadow: the same triangle slid down the light onto the ground.
            Vec3 s[3] = { a, b, c };
            for (Vec3& p : s) {
                for (int k = 0; k < 2; ++k) {
                    const float h = p.y - groundAt(p.x, p.z);
                    if (h <= 0.0f && k == 0) break;
                    p = p - L * (h / L.y);
                }
                p.y = groundAt(p.x, p.z) + 0.004f;
            }
            tri(s[0], s[1], s[2], Vec3(0.20f, 0.21f, 0.20f), false);
        }
    }

    static Vec3 skin(const SkinVertex& v, const std::vector<Mat4>& mats) {
        Vec3 p;
        for (int k = 0; k < 4; ++k)
            if (v.weight[k]) p += transformPoint(mats[v.bone[k]], v.pos) * ((float)v.weight[k] / 255.0f);
        return p;
    }

    void dot3(const Vec3& p, const Vec3& col, int r = 3) {
        float x, y, z;
        if (!project(p, x, y, z)) return;
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) if (i * i + j * j <= r * r) put((int)x + i, (int)y + j, col);
    }

    // Digits, a few letters: enough for "t0.35 roll".
    void text(int x, int y, const std::string& s, const Vec3& col = Vec3(0.05f, 0.05f, 0.05f)) {
        for (char ch : s) { glyph(x, y, ch, col); x += 8; }
    }

    bool save(const char* path) const {
        const int W = m_cols * m_cw, H = m_rows * m_ch;
        std::vector<uint8_t> raw;
        raw.reserve((size_t)(H * (W * 3 + 1)));
        for (int y = 0; y < H; ++y) {
            raw.push_back(0);
            raw.insert(raw.end(), m_px.begin() + (size_t)y * W * 3, m_px.begin() + (size_t)(y + 1) * W * 3);
        }
        std::vector<uint8_t> z = { 0x78, 0x01 };
        for (size_t i = 0; i < raw.size(); i += 65535) {
            const size_t n = std::min<size_t>(65535, raw.size() - i);
            z.push_back(i + n >= raw.size() ? 1 : 0);
            z.push_back((uint8_t)n); z.push_back((uint8_t)(n >> 8));
            z.push_back((uint8_t)~n); z.push_back((uint8_t)(~n >> 8));
            z.insert(z.end(), raw.begin() + i, raw.begin() + i + n);
        }
        uint32_t a = 1, b = 0;
        for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
        be32(z, (b << 16) | a);
        FILE* f = nullptr;
#ifdef _MSC_VER
        fopen_s(&f, path, "wb");
#else
        f = std::fopen(path, "wb");
#endif
        if (!f) return false;
        const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
        std::fwrite(sig, 1, 8, f);
        std::vector<uint8_t> h;
        be32(h, (uint32_t)W); be32(h, (uint32_t)H);
        h.push_back(8); h.push_back(2); h.push_back(0); h.push_back(0); h.push_back(0);
        chunk(f, "IHDR", h); chunk(f, "IDAT", z); chunk(f, "IEND", {});
        std::fclose(f);
        return true;
    }

    int cw() const { return m_cw; }
    int ch() const { return m_ch; }

private:
    static Vec3 light() { return normalize(Vec3(0.35f, 0.85f, -0.30f)); }

    void put(int x, int y, const Vec3& c) {
        if (x < 0 || y < 0 || x >= m_cw || y >= m_ch) return;
        const size_t o = ((size_t)(m_y0 + y) * (size_t)(m_cols * m_cw) + (size_t)(m_x0 + x)) * 3;
        m_px[o] = (uint8_t)(saturate(c.x) * 255.0f);
        m_px[o + 1] = (uint8_t)(saturate(c.y) * 255.0f);
        m_px[o + 2] = (uint8_t)(saturate(c.z) * 255.0f);
    }

    bool project(const Vec3& p, float& x, float& y, float& z) const {
        const Vec3 d = p - m_eye;
        z = dot(d, m_f);
        if (z < 0.05f) return false;
        x = 0.5f * (float)m_cw + dot(d, m_r) / z * m_focal;
        y = 0.5f * (float)m_ch - dot(d, m_u) / z * m_focal;
        return true;
    }

    void tri(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col, bool lit) {
        float x[3], y[3], z[3];
        if (!project(a, x[0], y[0], z[0]) || !project(b, x[1], y[1], z[1]) || !project(c, x[2], y[2], z[2])) return;
        Vec3 cc = col;
        if (lit) {
            Vec3 n = normalize(cross(b - a, c - a));
            if (dot(n, m_eye - a) < 0.0f) n = -n;
            cc = col * (0.42f + 0.62f * std::max(0.0f, dot(n, light())) + 0.14f * std::max(0.0f, dot(n, -m_f)));
        }
        const int x0 = std::max(0, (int)std::floor(std::min({ x[0], x[1], x[2] })));
        const int x1 = std::min(m_cw - 1, (int)std::ceil(std::max({ x[0], x[1], x[2] })));
        const int y0 = std::max(0, (int)std::floor(std::min({ y[0], y[1], y[2] })));
        const int y1 = std::min(m_ch - 1, (int)std::ceil(std::max({ y[0], y[1], y[2] })));
        const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (std::fabs(area) < 1.0e-6f) return;
        const float inv = 1.0f / area;
        for (int py = y0; py <= y1; ++py)
            for (int px = x0; px <= x1; ++px) {
                const float fx = (float)px + 0.5f, fy = (float)py + 0.5f;
                const float w1 = ((fx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (fy - y[0])) * inv;
                const float w2 = ((x[1] - x[0]) * (fy - y[0]) - (fx - x[0]) * (y[1] - y[0])) * inv;
                const float w0 = 1.0f - w1 - w2;
                if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
                const float zz = w0 * z[0] + w1 * z[1] + w2 * z[2];
                float& zb = m_z[(size_t)py * (size_t)m_cw + (size_t)px];
                if (zz >= zb) continue;
                zb = zz;
                put(px, py, cc);
            }
    }

    // 5 x 7 glyphs as seven hex rows, only what the labels use.
    void glyph(int x, int y, char ch, const Vec3& col) {
        struct G { char c; uint8_t r[7]; };
        static const G kG[] = {
            { '0', { 14,17,19,21,25,17,14 } }, { '1', { 4,12,4,4,4,4,14 } }, { '2', { 14,17,1,2,4,8,31 } },
            { '3', { 31,2,4,2,1,17,14 } }, { '4', { 2,6,10,18,31,2,2 } }, { '5', { 31,16,30,1,1,17,14 } },
            { '6', { 6,8,16,30,17,17,14 } }, { '7', { 31,1,2,4,8,8,8 } }, { '8', { 14,17,17,14,17,17,14 } },
            { '9', { 14,17,17,15,1,2,12 } }, { '.', { 0,0,0,0,0,12,12 } }, { '-', { 0,0,0,31,0,0,0 } },
            { 'a', { 0,0,14,1,15,17,15 } }, { 'b', { 16,16,30,17,17,17,30 } }, { 'c', { 0,0,14,16,16,17,14 } },
            { 'd', { 1,1,15,17,17,17,15 } }, { 'e', { 0,0,14,17,31,16,14 } }, { 'f', { 6,9,8,28,8,8,8 } },
            { 'g', { 0,15,17,17,15,1,14 } }, { 'h', { 16,16,22,25,17,17,17 } }, { 'i', { 4,0,12,4,4,4,14 } },
            { 'j', { 2,0,6,2,2,18,12 } }, { 'k', { 16,16,18,20,24,20,18 } }, { 'l', { 12,4,4,4,4,4,14 } },
            { 'm', { 0,0,26,21,21,17,17 } }, { 'n', { 0,0,22,25,17,17,17 } }, { 'o', { 0,0,14,17,17,17,14 } },
            { 'p', { 0,0,30,17,30,16,16 } }, { 'q', { 0,0,13,19,15,1,1 } }, { 'r', { 0,0,22,25,16,16,16 } },
            { 's', { 0,0,14,16,14,1,30 } }, { 't', { 8,8,28,8,8,9,6 } }, { 'u', { 0,0,17,17,17,19,13 } },
            { 'v', { 0,0,17,17,17,10,4 } }, { 'w', { 0,0,17,17,21,21,10 } }, { 'x', { 0,0,17,10,4,10,17 } },
            { 'y', { 0,0,17,17,15,1,14 } }, { 'z', { 0,0,31,2,4,8,31 } } };
        for (const G& g : kG)
            if (g.c == ch)
                for (int j = 0; j < 7; ++j)
                    for (int i = 0; i < 5; ++i)
                        if (g.r[j] & (16 >> i)) put(x + i, y + j, col);
    }

    static void be32(std::vector<uint8_t>& v, uint32_t x) {
        v.push_back((uint8_t)(x >> 24)); v.push_back((uint8_t)(x >> 16));
        v.push_back((uint8_t)(x >> 8));  v.push_back((uint8_t)x);
    }
    static void chunk(FILE* f, const char* id, const std::vector<uint8_t>& d) {
        std::vector<uint8_t> b;
        be32(b, (uint32_t)d.size());
        for (int i = 0; i < 4; ++i) b.push_back((uint8_t)id[i]);
        b.insert(b.end(), d.begin(), d.end());
        uint32_t crc = 0xffffffffu;
        for (size_t i = 4; i < b.size(); ++i) {
            crc ^= b[i];
            for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
        }
        be32(b, ~crc);
        std::fwrite(b.data(), 1, b.size(), f);
    }

    int m_cols, m_rows, m_cw, m_ch;
    int m_x0 = 0, m_y0 = 0;
    std::vector<uint8_t> m_px;
    std::vector<float>   m_z;
    std::vector<Vec3>    m_v;
    HeightFn m_ground;
    Vec3 m_eye, m_f, m_r, m_u;
    float m_focal = 1.0f;
};

} // namespace pm
