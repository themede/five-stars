// =============================================================================
//  BlockCompress.h - painted sets into BC5 and BC7 at load time.
//
//  The smallest encoder that keeps the quality: BC7 mode 6 (one line through
//  the block, sixteen steps, seven bit ends with a parity bit) and plain BC5
//  for the normals. It runs on every core and is faster than the PNG decoder
//  feeding it.
// =============================================================================
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>
#include "../gpu/Gfx.h"

namespace pm {
namespace bc {

// f(0) .. f(n - 1) on every core.
template <class F> void parallel(int n, F f) {
    const int threads = std::max(1, std::min(n, (int)std::thread::hardware_concurrency()));
    if (threads <= 1) { for (int i = 0; i < n; ++i) f(i); return; }
    std::atomic<int> next(0);
    std::vector<std::thread> t;
    for (int k = 0; k < threads; ++k)
        t.emplace_back([&] { for (;;) { const int i = next++; if (i >= n) break; f(i); } });
    for (std::thread& x : t) x.join();
}

struct Level { int w = 0, h = 0; std::vector<uint8_t> rgba; };      // RGBA8

// Colour is sRGB and its mips are averaged in linear light; alpha never is.
// Normal keeps red and green as BC5, everything else is BC7.
enum class MapKind { Colour, Normal, Orm, Detail };

using Mips = std::vector<std::vector<uint8_t>>;
struct Encoded { int w = 0, h = 0; Mips mips; };

// Every mip of one image, down to `minSize`, compressed.
Mips compress(Level base, MapKind kind, int minSize);

// One slice per layer; adds what it took to `bytes`.
gpu::Texture* upload(gpu::Device* dev, int w, int h, VkFormat fmt,
                     const std::vector<Mips>& slices, size_t& bytes);

// What compress() made, kept next to the set it was made from: decoding and
// encoding a district's worth of PNG takes seconds, reading this takes none.
// The key is stampFiles() of the sources, so a repainted set is encoded again.
// A cache that cannot be read or written is not an error, only a slow start.
uint64_t stampFiles(const std::vector<std::string>& paths);
bool readCache(const std::string& path, uint64_t key, std::vector<Encoded>& images);
void writeCache(const std::string& path, uint64_t key, const std::vector<Encoded>& images);

} // namespace bc
} // namespace pm
