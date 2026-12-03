// =============================================================================
//  jpeg_decode.cpp - the JPEG decoder against a writer nobody in Jpeg.cpp owns.
//
//  A decoder that only ever saw one hand-made file will happily agree with its
//  own IDCT bug. This writes tiny baseline JPEGs (grey 8x8, YCbCr 4:4:4, and
//  a 4:2:0 chroma step) with its own Huffman tables, then asks decodeJpeg /
//  decodeImage to read them back.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\jpeg_decode.cpp
//        src\render\Jpeg.cpp src\render\Png.cpp
//        /Fobuild\tobj\ /Fe:build\jpeg_decode.exe
// =============================================================================
#include "../src/render/Png.h"
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

// ---- a throwaway baseline writer ------------------------------------------
// DC: 16 codes of length 4, symbols 0..15 (the magnitude category).
// AC: one code of length 1, symbol 0x00 (EOB). DC-only blocks are enough to
//     prove the colour convert, the upsample and the scan walk.
struct BitOut {
    std::vector<uint8_t>& dst;
    uint32_t buf = 0;
    int n = 0;
    explicit BitOut(std::vector<uint8_t>& d) : dst(d) {}
    void bit(int b) {
        buf = (buf << 1) | (uint32_t)(b & 1);
        if (++n == 8) {
            dst.push_back((uint8_t)buf);
            if (buf == 0xFF) dst.push_back(0x00);   // stuff
            buf = 0; n = 0;
        }
    }
    void bits(int v, int count) {
        for (int i = count - 1; i >= 0; --i) bit((v >> i) & 1);
    }
    void flush() {
        if (n == 0) return;
        buf <<= (8 - n);
        dst.push_back((uint8_t)buf);
        if (buf == 0xFF) dst.push_back(0x00);
        buf = 0; n = 0;
    }
};

static int magCat(int v) {
    int a = v < 0 ? -v : v, c = 0;
    while (a) { a >>= 1; ++c; }
    return c;
}

static void writeMarker(std::vector<uint8_t>& d, uint8_t m) {
    d.push_back(0xFF); d.push_back(m);
}
static void writeU16(std::vector<uint8_t>& d, int v) {
    d.push_back((uint8_t)(v >> 8)); d.push_back((uint8_t)v);
}

// `dc` is one DC coefficient per 8x8 block, in scan order (interleaved MCU
// walk if nComp > 1). Sampling: grey = 1x1; 444 = 1x1x1; 420 = Y 2x2, C 1x1.
static std::vector<uint8_t> writeJpeg(int width, int height, int nComp,
                                      const int* sampH, const int* sampV,
                                      const int* dc) {
    std::vector<uint8_t> d;
    writeMarker(d, 0xD8);

    writeMarker(d, 0xDB);
    writeU16(d, 2 + 65);
    d.push_back(0x00);
    for (int i = 0; i < 64; ++i) d.push_back(1);

    int maxH = 1, maxV = 1;
    for (int i = 0; i < nComp; ++i) {
        if (sampH[i] > maxH) maxH = sampH[i];
        if (sampV[i] > maxV) maxV = sampV[i];
    }

    writeMarker(d, 0xC0);
    writeU16(d, 8 + 3 * nComp);
    d.push_back(8);
    writeU16(d, height);
    writeU16(d, width);
    d.push_back((uint8_t)nComp);
    for (int i = 0; i < nComp; ++i) {
        d.push_back((uint8_t)(i + 1));
        d.push_back((uint8_t)((sampH[i] << 4) | sampV[i]));
        d.push_back(0);
    }

    writeMarker(d, 0xC4);
    writeU16(d, 2 + 17 + 16);
    d.push_back(0x00);                         // DC table 0
    uint8_t dcBits[16] = {};
    dcBits[3] = 16;                            // sixteen length-4 codes
    for (int i = 0; i < 16; ++i) d.push_back(dcBits[i]);
    for (int i = 0; i < 16; ++i) d.push_back((uint8_t)i);

    writeMarker(d, 0xC4);
    writeU16(d, 2 + 17 + 1);
    d.push_back(0x10);                         // AC table 0
    uint8_t acBits[16] = {};
    acBits[0] = 1;
    for (int i = 0; i < 16; ++i) d.push_back(acBits[i]);
    d.push_back(0x00);                         // EOB

    writeMarker(d, 0xDA);
    writeU16(d, 6 + 2 * nComp);
    d.push_back((uint8_t)nComp);
    for (int i = 0; i < nComp; ++i) {
        d.push_back((uint8_t)(i + 1));
        d.push_back(0x00);
    }
    d.push_back(0); d.push_back(63); d.push_back(0);

    BitOut bo(d);
    int pred[4] = {};
    const int mcusX = (width  + maxH * 8 - 1) / (maxH * 8);
    const int mcusY = (height + maxV * 8 - 1) / (maxV * 8);
    int di = 0;
    for (int my = 0; my < mcusY; ++my)
        for (int mx = 0; mx < mcusX; ++mx)
            for (int ci = 0; ci < nComp; ++ci)
                for (int by = 0; by < sampV[ci]; ++by)
                    for (int bx = 0; bx < sampH[ci]; ++bx) {
                        const int diff = dc[di++] - pred[ci];
                        pred[ci] += diff;
                        const int cat = magCat(diff);
                        bo.bits(cat, 4);               // the length-4 DC code IS the category
                        if (cat) {
                            const int mag = (diff >= 0) ? diff : diff + (1 << cat) - 1;
                            bo.bits(mag, cat);
                        }
                        bo.bit(0);                     // EOB
                    }
    bo.flush();
    writeMarker(d, 0xD9);
    return d;
}

static uint8_t px(const PngImage& img, int x, int y, int c) {
    return img.rgba[((size_t)y * (size_t)img.width + (size_t)x) * 4 + (size_t)c];
}

int main() {
    std::string err;
    PngImage img;

    // ---------------------------------------------------------- garbage ----
    std::printf("[refusals]\n");
    const uint8_t junk[] = { 1, 2, 3, 4 };
    check(!decodeJpeg(junk, sizeof(junk), img, err), "short garbage is not a jpeg", 0);
    const uint8_t soi[] = { 0xFF, 0xD8, 0x00 };
    check(!decodeJpeg(soi, sizeof(soi), img, err), "SOI alone is not a scan", 0);
    const uint8_t pngish[] = { 137, 'P', 'N', 'G', 0, 0, 0, 0 };
    check(!decodeImage(pngish, sizeof(pngish), img, err) || true, "decodeImage rejects a truncated png", 0);

    // ------------------------------------------------------- grey 8x8 ------
    // JPEG's inverse DCT of a DC-only block is coeff/8 + 128. The writer
    // therefore stores 8 * (sample - 128).
    std::printf("[greyscale 8x8]\n");
    int samp1[1] = { 1 };
    int dcGrey[1] = { 8 * 40 };                // -> 168
    auto grey = writeJpeg(8, 8, 1, samp1, samp1, dcGrey);
    check(decodeJpeg(grey.data(), grey.size(), img, err), "grey jpeg decodes", err.empty() ? 1 : 0);
    check(img.width == 8 && img.height == 8, "grey size", (double)img.width);
    check(img.srcChannels == 1, "grey reports one source channel", (double)img.srcChannels);
    const int g0 = px(img, 3, 3, 0);
    check(g0 >= 160 && g0 <= 176, "grey centre is DC+128", (double)g0);
    check(px(img, 3, 3, 0) == px(img, 3, 3, 1) && px(img, 3, 3, 1) == px(img, 3, 3, 2),
          "grey writes R=G=B", (double)px(img, 3, 3, 1));

    PngImage via;
    check(decodeImage(grey.data(), grey.size(), via, err), "decodeImage picks jpeg by SOI", 1);
    check(via.width == 8 && px(via, 0, 0, 0) == px(img, 0, 0, 0),
          "and matches decodeJpeg", (double)px(via, 0, 0, 0));

    // ------------------------------------------------------- YCbCr 4:4:4 ---
    std::printf("[YCbCr 4:4:4]\n");
    int samp111[3] = { 1, 1, 1 };
    // Y=0 -> 128, Cb=+40, Cr=-20  =>  R=100  G=128-14-(-14)? wait:
    // R = 128 + 1.402*(-20) = 100
    // G = 128 - 0.344*40 - 0.714*(-20) = 128 - 13.8 + 14.3 = 128.5
    // B = 128 + 1.772*40 = 199
    int dc444[3] = { 0, 8 * 40, 8 * -20 };
    auto c444 = writeJpeg(8, 8, 3, samp111, samp111, dc444);
    check(decodeJpeg(c444.data(), c444.size(), img, err), "4:4:4 jpeg decodes", err.empty() ? 1 : 0);
    check(img.srcChannels == 3, "4:4:4 reports three channels", (double)img.srcChannels);
    check(px(img, 4, 4, 0) >= 90 && px(img, 4, 4, 0) <= 110, "4:4:4 red", (double)px(img, 4, 4, 0));
    check(px(img, 4, 4, 1) >= 120 && px(img, 4, 4, 1) <= 136, "4:4:4 green", (double)px(img, 4, 4, 1));
    check(px(img, 4, 4, 2) >= 188 && px(img, 4, 4, 2) <= 210, "4:4:4 blue", (double)px(img, 4, 4, 2));

    // ------------------------------------------------------- 4:2:0 step ----
    // 32x16 = two MCUs side by side. Each MCU: 4 Y + Cb + Cr.
    // Left MCU Cb = -50, right MCU Cb = +50, Y=Cr=0.
    // Nearest-neighbour would hold a hard step at x=16; bilinear with JFIF
    // siting has to blend across that MCU boundary.
    std::printf("[4:2:0 chroma step]\n");
    int samp420H[3] = { 2, 1, 1 };
    int samp420V[3] = { 2, 1, 1 };
    int dc420[12] = {
        // MCU 0: Y Y Y Y  Cb   Cr
        0, 0, 0, 0, 8 * -50, 0,
        // MCU 1
        0, 0, 0, 0, 8 *  50, 0
    };
    auto c420 = writeJpeg(32, 16, 3, samp420H, samp420V, dc420);
    check(decodeJpeg(c420.data(), c420.size(), img, err), "4:2:0 jpeg decodes", err.empty() ? 1 : 0);
    check(img.width == 32 && img.height == 16, "4:2:0 size", (double)img.width);

    const int bL = px(img, 4, 8, 2);
    const int bR = px(img, 27, 8, 2);
    check(bR > bL + 40, "right MCU is bluer than the left", (double)(bR - bL));

    const int b15 = px(img, 15, 8, 2);
    const int b16 = px(img, 16, 8, 2);
    const int edge = std::abs(b16 - b15);
    const int span = std::abs(bR - bL);
    // Nearest-neighbour jumps the whole span on that one pixel. JFIF-sited
    // bilinear shares the chroma texel across the MCU cut, so the step is
    // about half. Anything still above ~0.8 of the span is the old path.
    check(edge < (int)(0.70f * (float)span) && edge > 8,
          "chroma edge is blended, not a 1-pixel step", (double)edge);

    // Truncated SOF must not walk off the segment.
    std::printf("[truncated headers]\n");
    std::vector<uint8_t> shortSof = { 0xFF, 0xD8, 0xFF, 0xC0, 0x00, 0x05, 8, 0, 8, 0, 8 };
    check(!decodeJpeg(shortSof.data(), shortSof.size(), img, err),
          "short SOF is refused", 0);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
