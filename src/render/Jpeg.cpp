// =============================================================================
//  Jpeg.cpp - a JPEG decoder, baseline and progressive.
//
//  Needed because the textures inside a .glb are usually JPEG. PNG got this
//  engine its ground and its clothes; JPEG is what an exported character
//  actually carries, and without it every imported model arrives grey.
//
//  Scope: 8 bit, 1 or 3 components, Huffman coded, any sampling factors up to
//  4, restart markers, and both sequential and progressive coding. Arithmetic
//  coding and 12 bit samples are refused with a message.
//
//  The shape of the decoder is worth stating, because it is what makes
//  progressive possible at all: every scan writes into a per-component array of
//  COEFFICIENTS, and the inverse DCT happens once, at the end, when they are
//  all in. A baseline image is then simply the case where one scan fills every
//  coefficient at once - the two paths are the same code with different limits,
//  rather than two decoders sharing a file.
//
//  Four things here are silent when wrong:
//
//  * JPEG reads its bits MOST significant first, the exact opposite of the
//    DEFLATE in Png.cpp. Sharing a bit reader between them is a trap.
//  * Inside entropy coded data a 0xFF byte is followed by a stuffed 0x00 that
//    is not data. Miss it and the image decodes perfectly until the first
//    bright pixel.
//  * The DC coefficient is a DIFFERENCE from the previous block of the same
//    component. It must be cleared at every restart marker, or the image drifts
//    in brightness, in bands, from wherever the mistake was made.
//  * A scan naming ONE component is not interleaved and walks that component's
//    own block grid, which is not the MCU padded one. Use the padded width and
//    a 4:2:0 image decodes with its chroma sheared.
// =============================================================================
#include "Png.h"
#include <cmath>
#include <cstring>
#include <vector>

namespace pm {
namespace {

const int kZigZag[64] = {
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};

struct HuffTable {
    uint8_t bits[17] = {};
    uint8_t vals[256] = {};
    int     mincode[17] = {};
    int     maxcode[18] = {};
    int     valptr[17] = {};
    bool    present = false;

    void build() {
        int code = 0, k = 0;
        for (int len = 1; len <= 16; ++len) {
            valptr[len] = k;
            mincode[len] = code;
            code += bits[len];
            k += bits[len];
            maxcode[len] = bits[len] ? code - 1 : -1;
            code <<= 1;
        }
        maxcode[17] = 0x7FFFFFFF;
        present = true;
    }
};

struct Component {
    int id = 0, h = 1, v = 1, tq = 0;
    int td = 0, ta = 0;
    int dcPred = 0;
    int blocksPerLine = 0, blocksPerCol = 0;      // MCU padded
    int nonIntBlocksX = 0, nonIntBlocksY = 0;     // this component's own grid
    std::vector<int16_t> coeff;                   // 64 per block
    std::vector<uint8_t> plane;
    int planeW = 0, planeH = 0;
};

struct JpegBits {
    const uint8_t* p = nullptr;
    size_t size = 0, pos = 0;
    uint32_t buf = 0;
    int count = 0;
    bool overrun = false;
    bool hitMarker = false;

    void reset() { buf = 0; count = 0; hitMarker = false; }

    int bit() {
        if (count == 0) {
            if (pos >= size) { overrun = true; return 0; }
            uint8_t b = p[pos];
            if (b == 0xFF) {
                const uint8_t next = (pos + 1 < size) ? p[pos + 1] : 0xD9;
                if (next == 0x00) {
                    pos += 2;                 // a stuffed zero, not data
                } else {
                    hitMarker = true;         // a real marker: the scan is over
                    return 0;
                }
            } else {
                ++pos;
            }
            buf = b;
            count = 8;
        }
        --count;
        return (int)((buf >> count) & 1u);
    }
    int bits(int n) {
        int v = 0;
        for (int i = 0; i < n; ++i) v = (v << 1) | bit();
        return v;
    }
};

int decodeHuff(JpegBits& br, const HuffTable& t) {
    int code = br.bit();
    int len = 1;
    while (len <= 16 && (t.maxcode[len] < 0 || code > t.maxcode[len])) {
        code = (code << 1) | br.bit();
        ++len;
        if (br.overrun) return -1;
    }
    if (len > 16) return -1;
    return t.vals[(size_t)(t.valptr[len] + code - t.mincode[len])];
}

// A magnitude category then that many bits; the value is signed with the
// negative half offset. The "extend" of the specification.
int receiveExtend(JpegBits& br, int s) {
    if (s == 0) return 0;
    const int v = br.bits(s);
    return (v < (1 << (s - 1))) ? v - (1 << s) + 1 : v;
}

// A plain separable float IDCT. Slower than AAN and perfectly clear; this runs
// once per image at load, not per frame.
void idct8x8(const int16_t* in, const uint16_t* quant, uint8_t* out, int outStride) {
    static float c[8][8];
    static bool built = false;
    if (!built) {
        for (int u = 0; u < 8; ++u)
            for (int x = 0; x < 8; ++x)
                c[u][x] = (float)((u == 0 ? 0.353553390593f : 0.5f) *
                                  std::cos((2.0 * x + 1.0) * u * 3.14159265358979 / 16.0));
        built = true;
    }
    float tmp[64];
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) {
            float s = 0.0f;
            for (int u = 0; u < 8; ++u) s += c[u][x] * (float)((int)in[y * 8 + u] * (int)quant[y * 8 + u]);
            tmp[y * 8 + x] = s;
        }
    for (int x = 0; x < 8; ++x)
        for (int y = 0; y < 8; ++y) {
            float s = 0.0f;
            for (int v = 0; v < 8; ++v) s += c[v][y] * tmp[v * 8 + x];
            const int val = (int)std::lround(s) + 128;
            out[y * outStride + x] = (uint8_t)(val < 0 ? 0 : (val > 255 ? 255 : val));
        }
}

uint8_t clamp8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

} // namespace

// ---------------------------------------------------------------------------
bool decodeJpeg(const uint8_t* data, size_t size, PngImage& out, std::string& error) {
    error.clear();
    out = PngImage();
    if (size < 4 || data[0] != 0xFF || data[1] != 0xD8) { error = "jpeg: no SOI"; return false; }

    uint16_t quant[4][64] = {};
    HuffTable dcTab[4], acTab[4];
    std::vector<Component> comps;
    int width = 0, height = 0;
    int restartInterval = 0;
    int maxH = 1, maxV = 1;
    int mcusX = 0, mcusY = 0;
    bool sawFrame = false, progressive = false, decodedAny = false;

    size_t pos = 2;
    while (pos + 1 < size) {
        if (data[pos] != 0xFF) { ++pos; continue; }
        const uint8_t marker = data[pos + 1];
        pos += 2;
        if (marker == 0xFF) { --pos; continue; }                  // fill byte
        if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) continue;
        if (marker == 0xD9) break;                                 // EOI
        if (pos + 2 > size) break;

        const size_t segLen = ((size_t)data[pos] << 8) | data[pos + 1];
        if (segLen < 2 || pos + segLen > size) { error = "jpeg: bad segment length"; return false; }
        const uint8_t* seg = data + pos + 2;
        const size_t segSize = segLen - 2;

        switch (marker) {
            case 0xDB: {                                           // DQT
                size_t k = 0;
                while (k < segSize) {
                    const int pq = seg[k] >> 4, tq = seg[k] & 15;
                    ++k;
                    if (tq > 3) { error = "jpeg: quant table id out of range"; return false; }
                    if (k + (pq ? 128u : 64u) > segSize) { error = "jpeg: quant table overruns"; return false; }
                    for (int i = 0; i < 64; ++i) {
                        if (pq) { quant[tq][kZigZag[i]] = (uint16_t)((seg[k] << 8) | seg[k + 1]); k += 2; }
                        else    { quant[tq][kZigZag[i]] = seg[k]; ++k; }
                    }
                }
                break;
            }
            case 0xC4: {                                           // DHT
                size_t k = 0;
                while (k + 17 <= segSize) {
                    const int tc = seg[k] >> 4, th = seg[k] & 15;
                    ++k;
                    if (th > 3 || tc > 1) { error = "jpeg: huffman table id out of range"; return false; }
                    HuffTable& t = (tc == 0) ? dcTab[th] : acTab[th];
                    t = HuffTable();
                    int total = 0;
                    for (int i = 1; i <= 16; ++i) { t.bits[i] = seg[k + (size_t)i - 1]; total += t.bits[i]; }
                    k += 16;
                    if (total > 256 || k + (size_t)total > segSize) { error = "jpeg: huffman table overruns"; return false; }
                    for (int i = 0; i < total; ++i) t.vals[i] = seg[k + (size_t)i];
                    k += (size_t)total;
                    t.build();
                }
                break;
            }
            case 0xC0: case 0xC1: case 0xC2: {                     // SOF0/1 baseline, SOF2 progressive
                if (segSize < 6) { error = "jpeg: short SOF"; return false; }
                if (seg[0] != 8) { error = "jpeg: only 8 bit samples are supported"; return false; }
                progressive = (marker == 0xC2);
                height = (seg[1] << 8) | seg[2];
                width  = (seg[3] << 8) | seg[4];
                const int n = seg[5];
                if (n != 1 && n != 3) { error = "jpeg: only greyscale and YCbCr are supported"; return false; }
                if (width <= 0 || height <= 0) { error = "jpeg: zero sized"; return false; }
                if (segSize < 6 + (size_t)n * 3) { error = "jpeg: short SOF"; return false; }
                comps.assign((size_t)n, Component());
                for (int i = 0; i < n; ++i) {
                    Component& c = comps[(size_t)i];
                    c.id = seg[6 + i * 3];
                    c.h  = seg[7 + i * 3] >> 4;
                    c.v  = seg[7 + i * 3] & 15;
                    c.tq = seg[8 + i * 3];
                    if (c.h < 1 || c.h > 4 || c.v < 1 || c.v > 4) {
                        error = "jpeg: sampling factor out of range"; return false;
                    }
                    if (c.h > maxH) maxH = c.h;
                    if (c.v > maxV) maxV = c.v;
                }
                mcusX = (width  + maxH * 8 - 1) / (maxH * 8);
                mcusY = (height + maxV * 8 - 1) / (maxV * 8);
                for (Component& c : comps) {
                    c.blocksPerLine = mcusX * c.h;
                    c.blocksPerCol  = mcusY * c.v;
                    // The component's OWN grid, for the scans that name it alone.
                    c.nonIntBlocksX = ((width  * c.h + maxH - 1) / maxH + 7) / 8;
                    c.nonIntBlocksY = ((height * c.v + maxV - 1) / maxV + 7) / 8;
                    c.coeff.assign((size_t)c.blocksPerLine * (size_t)c.blocksPerCol * 64, 0);
                }
                sawFrame = true;
                break;
            }
            case 0xC8: case 0xC3: case 0xC5: case 0xC6: case 0xC7:
            case 0xC9: case 0xCA: case 0xCB: case 0xCD: case 0xCE: case 0xCF:
                error = "jpeg: unsupported coding process (arithmetic or lossless)";
                return false;
            case 0xDD:                                             // DRI
                if (segSize >= 2) restartInterval = (seg[0] << 8) | seg[1];
                break;

            case 0xDA: {                                           // SOS
                if (!sawFrame) { error = "jpeg: scan before frame"; return false; }
                if (segSize < 4) { error = "jpeg: short SOS"; return false; }
                const int ns = seg[0];
                if (ns < 1 || (size_t)ns > comps.size()) { error = "jpeg: scan names the wrong number of components"; return false; }
                if (segSize < 1 + (size_t)ns * 2 + 3) { error = "jpeg: short SOS"; return false; }

                std::vector<Component*> scan;
                for (int i = 0; i < ns; ++i) {
                    const int cid = seg[1 + i * 2];
                    Component* found = nullptr;
                    for (Component& c : comps) if (c.id == cid) found = &c;
                    if (!found) { error = "jpeg: scan names a component the frame does not have"; return false; }
                    found->td = seg[2 + i * 2] >> 4;
                    found->ta = seg[2 + i * 2] & 15;
                    scan.push_back(found);
                }
                const int Ss = seg[1 + ns * 2];
                const int Se = seg[2 + ns * 2];
                const int Ah = seg[3 + ns * 2] >> 4;
                const int Al = seg[3 + ns * 2] & 15;
                if (Ss > 63 || Se > 63 || Ss > Se) { error = "jpeg: bad spectral selection"; return false; }

                JpegBits br;
                br.p = data; br.size = size; br.pos = pos + segLen;

                for (Component* c : scan) c->dcPred = 0;
                int eobrun = 0;
                int sinceRestart = 0;

                // One block of one component, in whichever of the four modes
                // this scan is. Baseline is the first branch with Ss=0, Se=63,
                // Ah=Al=0 - it is not a separate path.
                auto decodeBlock = [&](Component& c, int16_t* blk) -> bool {
                    if (Ss == 0) {
                        if (Ah == 0) {
                            const HuffTable& dt = dcTab[c.td];
                            if (!dt.present) { error = "jpeg: scan uses an undefined DC table"; return false; }
                            const int t = decodeHuff(br, dt);
                            if (t < 0 || t > 16) { error = "jpeg: bad DC code"; return false; }
                            c.dcPred += receiveExtend(br, t);
                            blk[0] = (int16_t)(c.dcPred * (1 << Al));
                        } else {
                            // DC refinement: one more bit of the same value.
                            if (br.bit()) blk[0] = (int16_t)(blk[0] | (1 << Al));
                        }
                        if (Se == 0) return true;
                    }

                    const int kStart = (Ss == 0) ? 1 : Ss;
                    const HuffTable& at = acTab[c.ta];
                    if (!at.present) { error = "jpeg: scan uses an undefined AC table"; return false; }

                    if (Ah == 0) {
                        // AC first pass, with end-of-band runs.
                        if (eobrun > 0) { --eobrun; return true; }
                        for (int k = kStart; k <= Se; ) {
                            const int rs = decodeHuff(br, at);
                            if (rs < 0) { error = "jpeg: bad AC code"; return false; }
                            const int r = rs >> 4, s = rs & 15;
                            if (s == 0) {
                                if (r < 15) {
                                    eobrun = (1 << r) - 1;
                                    if (r) eobrun += br.bits(r);
                                    break;
                                }
                                k += 16;
                                continue;
                            }
                            k += r;
                            if (k > Se) break;
                            blk[kZigZag[k]] = (int16_t)(receiveExtend(br, s) * (1 << Al));
                            ++k;
                        }
                        return true;
                    }

                    // AC refinement. The fiddliest corner of JPEG: every
                    // coefficient that is ALREADY non-zero takes one correction
                    // bit whether or not this pass has anything else to say
                    // about it, and those bits are interleaved with the run
                    // length coding of the newly non-zero ones.
                    const int p1 =  1 << Al;
                    const int m1 = -1 << Al;
                    int k = kStart;

                    if (eobrun <= 0) {
                        for (; k <= Se; ) {
                            const int rs = decodeHuff(br, at);
                            if (rs < 0) { error = "jpeg: bad AC refinement code"; return false; }
                            int r = rs >> 4;
                            const int s = rs & 15;
                            int value = 0;
                            if (s == 0) {
                                if (r < 15) {
                                    eobrun = (1 << r);
                                    if (r) eobrun += br.bits(r);
                                    break;
                                }
                                // r == 15: skip sixteen ZERO coefficients
                            } else {
                                value = br.bit() ? p1 : m1;
                            }
                            while (k <= Se) {
                                int16_t& cf = blk[kZigZag[k]];
                                if (cf != 0) {
                                    if (br.bit() && (cf & p1) == 0)
                                        cf = (int16_t)(cf + (cf >= 0 ? p1 : m1));
                                } else {
                                    if (r == 0) {
                                        if (value) cf = (int16_t)value;
                                        ++k;
                                        break;
                                    }
                                    --r;
                                }
                                ++k;
                            }
                        }
                    }
                    if (eobrun > 0) {
                        // Inside an end-of-band run the newly coded values stop,
                        // but the correction bits for coefficients that are
                        // already non-zero do NOT.
                        for (; k <= Se; ++k) {
                            int16_t& cf = blk[kZigZag[k]];
                            if (cf != 0 && br.bit() && (cf & p1) == 0)
                                cf = (int16_t)(cf + (cf >= 0 ? p1 : m1));
                        }
                        --eobrun;
                    }
                    return true;
                };

                auto handleRestart = [&]() {
                    br.reset();
                    while (br.pos + 1 < size &&
                           !(data[br.pos] == 0xFF && data[br.pos + 1] >= 0xD0 && data[br.pos + 1] <= 0xD7))
                        ++br.pos;
                    if (br.pos + 1 < size) br.pos += 2;
                    for (Component* c : scan) c->dcPred = 0;
                    eobrun = 0;
                    sinceRestart = 0;
                };

                if (ns == 1) {
                    // Not interleaved: walk this component's own block grid.
                    Component& c = *scan[0];
                    for (int by = 0; by < c.nonIntBlocksY; ++by) {
                        for (int bx = 0; bx < c.nonIntBlocksX; ++bx) {
                            if (restartInterval && sinceRestart == restartInterval) handleRestart();
                            int16_t* blk = &c.coeff[((size_t)by * (size_t)c.blocksPerLine + (size_t)bx) * 64];
                            if (!decodeBlock(c, blk)) return false;
                            ++sinceRestart;
                        }
                    }
                } else {
                    for (int my = 0; my < mcusY; ++my) {
                        for (int mx = 0; mx < mcusX; ++mx) {
                            if (restartInterval && sinceRestart == restartInterval) handleRestart();
                            for (Component* cp : scan) {
                                Component& c = *cp;
                                for (int by = 0; by < c.v; ++by)
                                    for (int bx = 0; bx < c.h; ++bx) {
                                        const int gx = mx * c.h + bx;
                                        const int gy = my * c.v + by;
                                        int16_t* blk = &c.coeff[((size_t)gy * (size_t)c.blocksPerLine + (size_t)gx) * 64];
                                        if (!decodeBlock(c, blk)) return false;
                                    }
                            }
                            ++sinceRestart;
                        }
                    }
                }
                decodedAny = true;

                // Step to the marker this scan ran into and keep reading: a
                // progressive image has several scans and this is not the end.
                pos = br.pos;
                while (pos + 1 < size && !(data[pos] == 0xFF && data[pos + 1] != 0x00 &&
                                           !(data[pos + 1] >= 0xD0 && data[pos + 1] <= 0xD7)))
                    ++pos;
                continue;
            }
            default:
                break;                                             // APPn, COM and the rest
        }
        pos += segLen;
    }

    if (!sawFrame || !decodedAny) { error = "jpeg: no scan found"; return false; }

    // ---- coefficients are all in: transform, then colour --------------------
    for (Component& c : comps) {
        c.planeW = c.blocksPerLine * 8;
        c.planeH = c.blocksPerCol * 8;
        c.plane.assign((size_t)c.planeW * (size_t)c.planeH, 128);
        for (int by = 0; by < c.blocksPerCol; ++by)
            for (int bx = 0; bx < c.blocksPerLine; ++bx)
                idct8x8(&c.coeff[((size_t)by * (size_t)c.blocksPerLine + (size_t)bx) * 64],
                        quant[c.tq],
                        &c.plane[(size_t)(by * 8) * (size_t)c.planeW + (size_t)(bx * 8)],
                        c.planeW);
    }

    out.width = width;
    out.height = height;
    out.srcChannels = (int)comps.size();
    out.srcBits = 8;
    out.hasAlpha = false;
    out.rgba.assign((size_t)width * (size_t)height * 4, 255);

    // JFIF chroma siting: a subsampled sample sits in the centre of the
    // luma cells it covers, not on the top-left of them. Nearest-neighbour
    // from the integer map `x * h / maxH` pins every chroma block to a hard
    // edge, which is what made imported 4:2:0 skins look tiled.
    auto sample = [&](const Component& c, int x, int y) -> float {
        const float fx = ((float)x + 0.5f) * (float)c.h / (float)maxH - 0.5f;
        const float fy = ((float)y + 0.5f) * (float)c.v / (float)maxV - 0.5f;
        const int x0 = (int)std::floor(fx);
        const int y0 = (int)std::floor(fy);
        const float tx = fx - (float)x0;
        const float ty = fy - (float)y0;
        auto at = [&](int ix, int iy) -> float {
            if (ix < 0) ix = 0;
            if (iy < 0) iy = 0;
            if (ix >= c.planeW) ix = c.planeW - 1;
            if (iy >= c.planeH) iy = c.planeH - 1;
            return (float)c.plane[(size_t)iy * (size_t)c.planeW + (size_t)ix];
        };
        const float a = at(x0, y0) * (1.0f - tx) + at(x0 + 1, y0) * tx;
        const float b = at(x0, y0 + 1) * (1.0f - tx) + at(x0 + 1, y0 + 1) * tx;
        return a * (1.0f - ty) + b * ty;
    };

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint8_t* q = &out.rgba[((size_t)y * (size_t)width + (size_t)x) * 4];
            if (comps.size() == 1) {
                q[0] = q[1] = q[2] = clamp8((int)std::lround(sample(comps[0], x, y)));
            } else {
                const float Y  = sample(comps[0], x, y);
                const float Cb = sample(comps[1], x, y) - 128.0f;
                const float Cr = sample(comps[2], x, y) - 128.0f;
                q[0] = clamp8((int)std::lround(Y + 1.402f * Cr));
                q[1] = clamp8((int)std::lround(Y - 0.344136f * Cb - 0.714136f * Cr));
                q[2] = clamp8((int)std::lround(Y + 1.772f * Cb));
            }
        }
    }
    return true;
}

} // namespace pm
