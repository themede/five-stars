#include "BlockCompress.h"
#include "../core/Math.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>

namespace pm {
namespace bc {
namespace {

// ------------------------------------------------------- block compression ---
struct Bits {
    uint64_t lo = 0, hi = 0; int n = 0;
    void put(uint32_t v, int c) {
        for (int i = 0; i < c; ++i, ++n) {
            const uint64_t b = (v >> i) & 1u;
            if (n < 64) lo |= b << n; else hi |= b << (n - 64);
        }
    }
};

void bc7Block(const uint8_t px[16][4], uint8_t out[16]) {
    float mean[4] = {};
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 4; ++c) mean[c] += px[i][c];
    for (float& v : mean) v *= 1.0f / 16.0f;
    float cov[4][4] = {};
    for (int i = 0; i < 16; ++i) {
        float d[4];
        for (int c = 0; c < 4; ++c) d[c] = px[i][c] - mean[c];
        for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) cov[a][b] += d[a] * d[b];
    }
    for (int a = 0; a < 4; ++a) for (int b = 0; b < a; ++b) cov[a][b] = cov[b][a];
    float ax[4] = { 1.0f, 1.0f, 1.0f, 0.5f };
    for (int it = 0; it < 6; ++it) {
        float v[4] = {}, l = 0.0f;
        for (int a = 0; a < 4; ++a) { for (int b = 0; b < 4; ++b) v[a] += cov[a][b] * ax[b]; l = std::max(l, std::fabs(v[a])); }
        if (l < 1e-6f) break;
        for (int a = 0; a < 4; ++a) ax[a] = v[a] / l;
    }
    float len2 = 0.0f;
    for (float v : ax) len2 += v * v;
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < 16; ++i) {
        float t = 0.0f;
        for (int c = 0; c < 4; ++c) t += (px[i][c] - mean[c]) * ax[c];
        t /= std::max(len2, 1e-6f);
        lo = std::min(lo, t); hi = std::max(hi, t);
    }
    // Ends on a grid of seven bits plus one parity bit for the four channels.
    int e[2][4]; int pb[2];
    for (int k = 0; k < 2; ++k) {
        float v[4];
        for (int c = 0; c < 4; ++c) v[c] = clampf(mean[c] + ax[c] * (k ? hi : lo), 0.0f, 255.0f);
        float bestErr = 1e9f; int best = 0;
        for (int p = 0; p < 2; ++p) {
            float err = 0.0f;
            for (int c = 0; c < 4; ++c) { const float q = clampf(std::floor((v[c] - p) * 0.5f + 0.5f), 0.0f, 127.0f) * 2.0f + p; err += (q - v[c]) * (q - v[c]); }
            if (err < bestErr) { bestErr = err; best = p; }
        }
        pb[k] = best;
        for (int c = 0; c < 4; ++c) e[k][c] = (int)clampf(std::floor((v[c] - best) * 0.5f + 0.5f), 0.0f, 127.0f);
    }
    float a[4], d[4], dd = 0.0f;
    for (int c = 0; c < 4; ++c) { a[c] = (float)(e[0][c] * 2 + pb[0]); d[c] = (float)(e[1][c] * 2 + pb[1]) - a[c]; dd += d[c] * d[c]; }
    static const int w[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
    int idx[16];
    for (int i = 0; i < 16; ++i) {
        float t = 0.0f;
        if (dd > 1e-6f) { for (int c = 0; c < 4; ++c) t += (px[i][c] - a[c]) * d[c]; t = clampf(t / dd, 0.0f, 1.0f); }
        int k = (int)(t * 15.0f + 0.5f);
        const float target = t * 64.0f;
        if (k > 0  && std::fabs(w[k - 1] - target) < std::fabs(w[k] - target)) --k;
        if (k < 15 && std::fabs(w[k + 1] - target) < std::fabs(w[k] - target)) ++k;
        idx[i] = k;
    }
    if (idx[0] & 8) {                    // the first index is stored one bit short
        for (int& k : idx) k = 15 - k;
        for (int c = 0; c < 4; ++c) std::swap(e[0][c], e[1][c]);
        std::swap(pb[0], pb[1]);
    }
    Bits b;
    b.put(1u << 6, 7);
    for (int c = 0; c < 4; ++c) { b.put((uint32_t)e[0][c], 7); b.put((uint32_t)e[1][c], 7); }
    b.put((uint32_t)pb[0], 1); b.put((uint32_t)pb[1], 1);
    b.put((uint32_t)idx[0], 3);
    for (int i = 1; i < 16; ++i) b.put((uint32_t)idx[i], 4);
    std::memcpy(out, &b.lo, 8); std::memcpy(out + 8, &b.hi, 8);
}

void bc4Block(const uint8_t v[16], uint8_t out[8]) {
    int lo = 255, hi = 0;
    for (int i = 0; i < 16; ++i) { lo = std::min(lo, (int)v[i]); hi = std::max(hi, (int)v[i]); }
    out[0] = (uint8_t)hi; out[1] = (uint8_t)lo;      // hi > lo: the eight step palette
    uint64_t bits = 0;
    const int range = hi - lo;
    for (int i = 0; i < 16; ++i) {
        int k = 0;
        if (range > 0) {
            const int s = (int)((float)(hi - v[i]) / (float)range * 7.0f + 0.5f);   // 0 = hi, 7 = lo
            k = s == 0 ? 0 : (s == 7 ? 1 : s + 1);
        }
        bits |= (uint64_t)k << (i * 3);
    }
    for (int i = 0; i < 6; ++i) out[2 + i] = (uint8_t)(bits >> (i * 8));
}

struct SrgbTables {
    float toLin[256]; uint8_t toSrgb[4096];
    SrgbTables() {
        for (int i = 0; i < 256; ++i) { const float v = i / 255.0f; toLin[i] = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
        for (int i = 0; i < 4096; ++i) { const float v = (i + 0.5f) / 4096.0f; const float s = v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f; toSrgb[i] = (uint8_t)clampf(s * 255.0f + 0.5f, 0.0f, 255.0f); }
    }
};

Level half(const Level& s, MapKind kind) {
    static const SrgbTables T;
    Level d; d.w = std::max(1, s.w / 2); d.h = std::max(1, s.h / 2);
    d.rgba.resize((size_t)d.w * d.h * 4);
    parallel((d.h + 63) / 64, [&](int band) {
        for (int y = band * 64; y < std::min(d.h, band * 64 + 64); ++y) for (int x = 0; x < d.w; ++x) {
            const uint8_t* p[4]; int n = 0;
            for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i)
                p[n++] = &s.rgba[((size_t)std::min(s.h - 1, y * 2 + j) * s.w + std::min(s.w - 1, x * 2 + i)) * 4];
            uint8_t* q = &d.rgba[((size_t)y * d.w + x) * 4];
            if (kind == MapKind::Colour) {
                for (int c = 0; c < 3; ++c) {
                    const float v = (T.toLin[p[0][c]] + T.toLin[p[1][c]] + T.toLin[p[2][c]] + T.toLin[p[3][c]]) * 0.25f;
                    q[c] = T.toSrgb[std::min(4095, (int)(v * 4096.0f))];
                }
                q[3] = (uint8_t)((p[0][3] + p[1][3] + p[2][3] + p[3][3] + 2) / 4);
            } else {
                for (int c = 0; c < 4; ++c) q[c] = (uint8_t)((p[0][c] + p[1][c] + p[2][c] + p[3][c] + 2) / 4);
            }
        }
    });
    return d;
}

} // namespace

Mips compress(Level base, MapKind kind, int minSize) {
    std::vector<std::vector<uint8_t>> out;
    for (;;) {
        const int bw = std::max(1, (base.w + 3) / 4), bh = std::max(1, (base.h + 3) / 4);
        std::vector<uint8_t> enc((size_t)bw * bh * 16);
        parallel((bh + 15) / 16, [&](int band) {
            for (int by = band * 16; by < std::min(bh, band * 16 + 16); ++by) for (int bx = 0; bx < bw; ++bx) {
                uint8_t px[16][4];
                for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i)
                    std::memcpy(px[j * 4 + i], &base.rgba[((size_t)std::min(base.h - 1, by * 4 + j) * base.w + std::min(base.w - 1, bx * 4 + i)) * 4], 4);
                uint8_t* q = &enc[((size_t)by * bw + bx) * 16];
                if (kind == MapKind::Normal) {
                    uint8_t r[16], g[16];
                    for (int i = 0; i < 16; ++i) { r[i] = px[i][0]; g[i] = px[i][1]; }
                    bc4Block(r, q); bc4Block(g, q + 8);
                } else bc7Block(px, q);
            }
        });
        out.push_back(std::move(enc));
        if (base.w <= minSize || base.h <= minSize) break;
        base = half(base, kind);
    }
    return out;
}

gpu::Texture* upload(gpu::Device* dev, int w, int h, VkFormat fmt,
                     const std::vector<Mips>& slices, size_t& bytes) {
    gpu::TextureDesc td;
    td.width = (uint32_t)w; td.height = (uint32_t)h;
    td.mips = (uint32_t)slices[0].size();
    td.layers = (uint32_t)slices.size();
    td.format = fmt;
    std::vector<const void*> p;
    for (const auto& s : slices) for (const auto& m : s) { p.push_back(m.data()); bytes += m.size(); }
    return dev->createTextureMips(td, p.data());
}

namespace {
constexpr uint64_t kCacheMagic = 0x3130434243424D50ull;      // "PMBCBC01": bump it when the encoder changes
struct File { FILE* f = nullptr; ~File() { if (f) fclose(f); } };
}

uint64_t stampFiles(const std::vector<std::string>& paths) {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { for (int i = 0; i < 8; ++i) { h ^= (v >> (i * 8)) & 255u; h *= 1099511628211ull; } };
    for (const std::string& p : paths) {
        std::error_code e;
        for (const char c : p.substr(p.find_last_of("\\/") + 1)) mix((uint8_t)c);
        mix((uint64_t)std::filesystem::file_size(p, e));
        mix((uint64_t)std::filesystem::last_write_time(p, e).time_since_epoch().count());
    }
    return h;
}

bool readCache(const std::string& path, uint64_t key, std::vector<Encoded>& images) {
    std::error_code e;
    const uint64_t size = (uint64_t)std::filesystem::file_size(path, e);
    File in;
    if (e || fopen_s(&in.f, path.c_str(), "rb") != 0 || !in.f) return false;
    auto get = [&](void* p, size_t n) { return fread(p, 1, n, in.f) == n; };
    uint64_t head[3] = {};
    if (!get(head, sizeof(head)) || head[0] != kCacheMagic || head[1] != key || head[2] > 4096u) return false;
    std::vector<Encoded> out((size_t)head[2]);
    for (Encoded& i : out) {
        uint32_t dim[3];
        if (!get(dim, sizeof(dim)) || dim[0] > 16384u || dim[1] > 16384u || dim[2] > 16u) return false;
        i.w = (int)dim[0]; i.h = (int)dim[1];
        i.mips.resize(dim[2]);
        for (std::vector<uint8_t>& m : i.mips) {
            uint64_t n = 0;
            if (!get(&n, 8) || n > size) return false;
            m.resize((size_t)n);
            if (!get(m.data(), m.size())) return false;
        }
    }
    images.swap(out);
    return true;
}

void writeCache(const std::string& path, uint64_t key, const std::vector<Encoded>& images) {
    // Under another name until it is whole: two games may be starting at once.
    const std::string part = path + "." + std::to_string((unsigned long long)std::chrono::steady_clock::now().time_since_epoch().count());
    bool ok = true;
    {
        File out;
        if (fopen_s(&out.f, part.c_str(), "wb") != 0 || !out.f) return;
        auto put = [&](const void* p, size_t n) { ok = ok && fwrite(p, 1, n, out.f) == n; };
        const uint64_t head[3] = { kCacheMagic, key, images.size() };
        put(head, sizeof(head));
        for (const Encoded& i : images) {
            const uint32_t dim[3] = { (uint32_t)i.w, (uint32_t)i.h, (uint32_t)i.mips.size() };
            put(dim, sizeof(dim));
            for (const std::vector<uint8_t>& m : i.mips) {
                const uint64_t n = m.size();
                put(&n, 8); put(m.data(), m.size());
            }
        }
        ok = fflush(out.f) == 0 && ok;
    }
    std::error_code e;
    if (ok) std::filesystem::rename(part, path, e);
    if (!ok || e) std::filesystem::remove(part, e);
}

} // namespace bc
} // namespace pm
