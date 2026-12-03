// =============================================================================
//  gpu_gfx.cpp - the renderer's device layer (src/gpu/Gfx.*) without a window,
//  under the validation layer: a draw with a constant buffer, a mip mapped
//  texture and a depth test, the D3D conventions the renderer relies on (clip
//  space y up, clockwise front faces, pixel shader inputs linked by semantic),
//  state that changes between draws and frames, and readback.
//
//  Build (Vulkan SDK, see docs/README.md "GPU"), from the repository root:
//    set B=-spirv -fspv-target-env=vulkan1.3 -fvk-use-dx-layout -fvk-use-dx-position-w
//    set R=-fvk-bind-register b1 0 1 0 -fvk-bind-register t3 0 3 1 -fvk-bind-register s2 0 22 1
//    dxc -T vs_6_0 -E VSMain %B% %R% tests\gpu_gfx.hlsl -Fo build\gpu_gfx_vs.spv
//    dxc -T ps_6_0 -E PSMain %B% %R% tests\gpu_gfx.hlsl -Fo build\gpu_gfx_ps.spv
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\gpu_gfx.cpp
//       src\gpu\Gfx.cpp src\gpu\Vk.cpp /Fobuild\tobj\ /Fe:build\gpu_gfx.exe
//  Run: build\gpu_gfx.exe [folder with the .spv files, default build]
// =============================================================================
#include "../src/gpu/Gfx.h"
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace pm::gpu;

static int g_fail = 0;
static void check(bool ok, const char* what, const std::string& detail = "") {
    printf("  [%s] %s %s\n", ok ? " ok " : "FAIL", what, detail.c_str());
    if (!ok) ++g_fail;
}

struct Vert { float x, y, z, u, v; };
struct DrawCB { float tint[4]; float offset[4]; };

static bool approx(const uint8_t* p, int r, int g, int b, int tol = 4) {
    return abs(p[0] - r) <= tol && abs(p[1] - g) <= tol && abs(p[2] - b) <= tol;
}
static std::string rgb(const uint8_t* p) {
    char buf[48]; snprintf(buf, sizeof buf, "(%d %d %d)", p[0], p[1], p[2]); return buf;
}

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "build";
    printf("device\n");
    Device dev;
    Device::Desc desc; desc.validation = true;
    const bool up = dev.init(desc);
    check(up, "headless device with validation", up ? "" : dev.lastError());
    if (!up) return 1;

    std::vector<uint32_t> vs, ps; std::string err;
    const bool loaded = loadSpirv(dir + "/gpu_gfx_vs.spv", vs, err) && loadSpirv(dir + "/gpu_gfx_ps.spv", ps, err);
    check(loaded, "SPIR-V loads", err);
    if (!loaded) return 1;
    const VertexElement layout[] = { { "POSITION", 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { "TEXCOORD", 0, VK_FORMAT_R32G32_SFLOAT, 12 } };
    Program* prog = dev.createProgram(vs, "VSMain", ps, "PSMain", layout, 2, err);
    check(prog != nullptr, "program, stages linked by semantic", err);
    if (!prog) return 1;

    // 4x4 red/blue checker, mips filled on the GPU: the 1x1 mip is purple.
    uint8_t px[4 * 4 * 4];
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 4; ++x) {
        uint8_t* p = px + (y * 4 + x) * 4; const bool red = ((x + y) & 1) != 0;
        p[0] = red ? 255 : 0; p[1] = 0; p[2] = red ? 0 : 255; p[3] = 255;
    }
    TextureDesc td; td.width = td.height = 4; td.mips = 0;
    const void* layers[1] = { px };
    Texture* tex = dev.createTexture(td, layers, true);
    TextureDesc rd; rd.width = rd.height = 64; rd.usage = UsageSampled | UsageColor;
    Texture* color = dev.createTexture(rd);
    TextureDesc dd = rd; dd.format = VK_FORMAT_D32_SFLOAT; dd.usage = UsageSampled | UsageDepth;
    Texture* depth = dev.createTexture(dd);
    ConstantBuffer* cb = dev.createConstantBuffer(sizeof(DrawCB));
    SamplerDesc sd; sd.filter = VK_FILTER_NEAREST; sd.mip = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    Sampler* samp = dev.sampler(sd);
    check(tex && color && depth && cb && samp, "texture with mips, targets, constant buffer, sampler");

    View* rtv = color->target(); View* dsv = depth->target();
    auto begin = [&](const float clear[4]) {
        dev.setRenderTargets(&rtv, 1, dsv);
        dev.clearColor(rtv, clear); dev.clearDepth(dsv, 1.0f);
        dev.setViewport(0, 0, 64, 64);
        dev.setProgram(prog); dev.setCB(1, cb); dev.setTexture(3, tex->srv()); dev.setSampler(2, samp);
    };
    auto drawTri = [&](const Vert* v, int n, DrawCB c) {
        cb->update(&c, sizeof c);
        dev.setVertexData(v, sizeof(Vert) * n, sizeof(Vert));
        dev.draw((uint32_t)n);
    };
    std::vector<uint8_t> img;

    printf("draw\n");
    {
        const float green[4] = { 0, 1, 0, 1 };
        begin(green);
        RasterState rs; rs.cull = VK_CULL_MODE_NONE; dev.setRaster(rs);
        // Top half of clip space (y > 0), at depth 0.5, white times the 1x1 mip.
        const Vert top[6] = { { -1, 0, 0.5f, 0, 0 }, { -1, 1, 0.5f, 0, 0 }, { 1, 1, 0.5f, 0, 0 },
                              { -1, 0, 0.5f, 0, 0 }, { 1, 1, 0.5f, 0, 0 }, { 1, 0, 0.5f, 0, 0 } };
        drawTri(top, 6, { { 1, 1, 1, 1 }, { 0, 0, 0, 2 } });
        // The whole screen at depth 0.7, red: hidden where the first quad is.
        const Vert all[6] = { { -1, -1, 0.5f, 0, 0 }, { -1, 1, 0.5f, 0, 0 }, { 1, 1, 0.5f, 0, 0 },
                              { -1, -1, 0.5f, 0, 0 }, { 1, 1, 0.5f, 0, 0 }, { 1, -1, 0.5f, 0, 0 } };
        drawTri(all, 6, { { 1, 0, 0, 1 }, { 0, 0, 0.2f, 2 } });
        // Mip 0, point sampled at a texel centre: (1.5, 0.5) is red.
        const Vert dot[3] = { { -1, -1, 0.1f, 0.375f, 0.125f }, { -1, -0.9f, 0.1f, 0.375f, 0.125f }, { -0.9f, -0.9f, 0.1f, 0.375f, 0.125f } };
        drawTri(dot, 3, { { 1, 1, 1, 1 }, { 0, 0, 0, 0 } });
        const bool ok = dev.readPixels(color, img);
        check(ok && img.size() == 64 * 64 * 4, "readback");
        if (ok) {
            const uint8_t* t = &img[(10 * 64 + 32) * 4]; const uint8_t* b = &img[(50 * 64 + 32) * 4];
            const uint8_t* m = &img[(62 * 64 + 0) * 4];
            check(approx(t, 128, 0, 128), "clip space y up is the top of the image, mips box filtered", "top " + rgb(t));
            check(approx(b, 128, 0, 0), "depth test, constant buffer changed between draws", "bottom " + rgb(b));
            check(approx(m, 255, 0, 0, 1), "mip 0 point sampled", rgb(m));
        }
    }

    printf("culling\n");
    const Vert cw[3]  = { { -1, -1, 0.5f, 0, 0 }, { -1, 1, 0.5f, 0, 0 }, { 1, 1, 0.5f, 0, 0 } };   // clockwise on screen
    const Vert ccw[3] = { { -1, -1, 0.5f, 0, 0 }, { 1, -1, 0.5f, 0, 0 }, { 1, 1, 0.5f, 0, 0 } };   // counter-clockwise
    for (int pass = 0; pass < 2; ++pass) {
        const float black[4] = { 0, 0, 0, 1 };
        begin(black);
        RasterState rs; rs.cull = pass == 0 ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE; dev.setRaster(rs);
        drawTri(cw, 3, { { 1, 1, 1, 1 }, { 0, 0, 0, 2 } });
        drawTri(ccw, 3, { { 0, 0, 1, 1 }, { 0, 0, 0, 2 } });
        dev.present(false);                       // headless: ends the frame, nothing to show
        if (!dev.readPixels(color, img)) { check(false, "readback"); continue; }
        const uint8_t* tl = &img[(5 * 64 + 5) * 4]; const uint8_t* br = &img[(58 * 64 + 58) * 4];
        if (pass == 0) {
            check(approx(tl, 128, 0, 128), "clockwise is the front face", rgb(tl));
            check(approx(br, 0, 0, 0), "counter-clockwise is culled with cull back", rgb(br));
        } else {
            check(approx(br, 0, 0, 128), "drawn with culling off, the next frame", rgb(br));
        }
    }

    printf("teardown\n");
    tex->release(); color->release(); depth->release(); cb->release(); prog->release();
    dev.flush();
    const int msgs = dev.validationMessages();
    check(msgs == 0, "validation layer silent", std::to_string(msgs) + " messages");
    dev.shutdown();
    printf(g_fail ? "\n%d FAILED\n" : "\nall ok\n", g_fail);
    return g_fail ? 1 : 0;
}
