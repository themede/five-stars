// gpu_vk.cpp - the Vulkan layer (src/gpu/Vk.*) on this machine's GPU.
//
// Checks: the layer comes up with validation on; a compute shader computes the
// forge's integer hash for 16 M elements and every one matches the CPU bit for
// bit; the forge's gradient noise rendered into a 2048x2048 RGBA32F storage
// image, copied back through a buffer, matches the CPU to float rounding; GPU
// times; and the validation layer reported nothing.
//
// Build (Vulkan SDK in C:\VulkanSDK\1.4.363.1, see docs/README.md "GPU"):
//   dxc -T cs_6_0 -E hashFill   -spirv -fspv-target-env=vulkan1.3 tests\gpu_vk.hlsl -Fo build\gpu_vk_hash.spv
//   dxc -T cs_6_0 -E noiseImage -spirv -fspv-target-env=vulkan1.3 tests\gpu_vk.hlsl -Fo build\gpu_vk_noise.spv
//   cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\gpu_vk.cpp src\gpu\Vk.cpp
//      /Fobuild\tobj\ /Fe:build\gpu_vk.exe
// Run from the repository root: build\gpu_vk.exe
#include "../src/gpu/Vk.h"
#include <cstdio>
#include <cmath>
#include <chrono>
#include <vector>

using namespace pm::gpu;
static int fails = 0;
static void check(bool ok, const char* what, const char* detail) { printf("  [%s] %s %s\n", ok ? " ok " : "FAIL", what, detail); if (!ok) ++fails; }

static uint32_t hsh(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}
static float fade(float t) { return t*t*t*(t*(t*6-15)+10); }
static float lerpf(float a, float b, float t) { return a + (b-a)*t; }
static float noise3(float px, float py, float pz) {
    int x = (int)std::floor(px), y = (int)std::floor(py), z = (int)std::floor(pz);
    float fx = px - x, fy = py - y, fz = pz - z, u = fade(fx), v = fade(fy), w = fade(fz);
    auto g = [&](int i, int j, int k) { uint32_t h = hsh(x+i, y+j, z+k) & 15; float dx = fx-i, dy = fy-j, dz = fz-k;
        float a = h < 8 ? dx : dy, b = h < 4 ? dy : ((h == 12 || h == 14) ? dx : dz); return ((h & 1) ? -a : a) + ((h & 2) ? -b : b); };
    float x00 = lerpf(g(0,0,0), g(1,0,0), u), x10 = lerpf(g(0,1,0), g(1,1,0), u), x01 = lerpf(g(0,0,1), g(1,0,1), u), x11 = lerpf(g(0,1,1), g(1,1,1), u);
    return lerpf(lerpf(x00, x10, v), lerpf(x01, x11, v), w);
}
struct Push { uint32_t count, width; float scale, pad; };

int main() {
    char b[512];
    printf("context\n");
    auto t0 = std::chrono::steady_clock::now();
    Context ctx; Context::Options o; o.validation = true; bool up = ctx.init(o);
    double initMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    snprintf(b, sizeof b, "%s, Vulkan %u.%u, validation %s, %.0f ms %s", up ? ctx.props().deviceName : "-", VK_API_VERSION_MAJOR(ctx.props().apiVersion), VK_API_VERSION_MINOR(ctx.props().apiVersion),
             ctx.validationOn() ? "on" : "OFF", initMs, up ? "" : ctx.lastError().c_str());
    check(up && ctx.validationOn(), "device with validation", b);
    if (!up) return 1;

    printf("hash on the GPU\n");
    {
        std::vector<uint32_t> spv; std::string e; bool ok = loadSpirv("build/gpu_vk_hash.spv", spv, e);
        check(ok, "SPIR-V from dxc loads", e.c_str());
        const uint32_t N = 16u << 20; Buffer out, rb;
        out.create(ctx, N*4ull, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, Mem::Device);
        rb.create(ctx, N*4ull, VK_BUFFER_USAGE_TRANSFER_DST_BIT, Mem::Readback);
        ComputePipeline cp; ok = ok && cp.create(ctx, spv, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER }, sizeof(Push), "hashFill");
        check(ok, "compute pipeline", "");
        if (ok) {
            cp.bindBuffer(ctx, 0, out); Push p = { N, 0, 0, 0 };
            double ms = timeGpu(ctx, [&](VkCommandBuffer cb) { cp.dispatch(cb, (N + 255)/256, 1, 1, &p); });
            ctx.submitAndWait([&](VkCommandBuffer cb) {
                memoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                VkBufferCopy c = { 0, 0, N*4ull }; vkCmdCopyBuffer(cb, out.buf, rb.buf, 1, &c); });
            std::vector<uint32_t> got(N); rb.read(ctx, got.data(), N*4ull);
            size_t bad = 0; for (uint32_t i = 0; i < N; ++i) { int k = (int)i; if (got[i] != hsh(k % 1021, k / 1021, k*7 - 3)) ++bad; }
            snprintf(b, sizeof b, "%zu of %u differ, %.3f ms GPU (%.1f G hashes/s)", bad, N, ms, N/ms*1e-6);
            check(bad == 0, "16 M hashes equal the CPU's", b);
        }
        cp.destroy(ctx); out.destroy(ctx); rb.destroy(ctx);
    }

    printf("noise into a storage image\n");
    {
        std::vector<uint32_t> spv; std::string e; bool ok = loadSpirv("build/gpu_vk_noise.spv", spv, e);
        const uint32_t W = 2048; Image im; Buffer rb;
        ok = ok && im.create(ctx, W, W, VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        ok = ok && rb.create(ctx, (VkDeviceSize)W*W*16, VK_BUFFER_USAGE_TRANSFER_DST_BIT, Mem::Readback);
        ComputePipeline cp; ok = ok && cp.create(ctx, spv, { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE }, sizeof(Push), "noiseImage");
        check(ok, "image, readback buffer and pipeline", e.c_str());
        if (ok) {
            cp.bindStorageImage(ctx, 0, im); Push p = { 0, W, 0.0137f, 0 };
            double ms = timeGpu(ctx, [&](VkCommandBuffer cb) {
                imageBarrier(cb, im.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
                cp.dispatch(cb, W/16, W/16, 1, &p); });
            ctx.submitAndWait([&](VkCommandBuffer cb) {
                imageBarrier(cb, im.img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { W, W, 1 };
                vkCmdCopyImageToBuffer(cb, im.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.buf, 1, &c); });
            std::vector<float> px((size_t)W*W*4); rb.read(ctx, px.data(), px.size()*4);
            float worst = 0, lo = 1e9f, hi = -1e9f;
            for (uint32_t y = 0; y < W; ++y) for (uint32_t x = 0; x < W; ++x) { float g = px[((size_t)y*W + x)*4], c = noise3(x*p.scale, y*p.scale, .5f*p.scale);
                worst = std::max(worst, std::fabs(g - c)); lo = std::min(lo, g); hi = std::max(hi, g); }
            snprintf(b, sizeof b, "max |GPU - CPU| %.2e, range %.3f..%.3f, %.3f ms GPU for 4.2 M texels", worst, lo, hi, ms);
            check(worst < 1e-4f && hi - lo > 1.f, "gradient noise matches the CPU", b);
        }
        cp.destroy(ctx); im.destroy(ctx); rb.destroy(ctx);
    }

    snprintf(b, sizeof b, "%d messages", ctx.validationMessages());
    check(ctx.validationMessages() == 0, "validation layer silent", b);
    ctx.shutdown();
    printf("\n%s\n", fails ? "FAILED" : "all ok");
    return fails ? 1 : 0;
}
