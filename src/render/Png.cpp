#include "Png.h"
#include <cstring>
#include <fstream>

namespace pm {
namespace {

// ---------------------------------------------------------------- bits ------
// DEFLATE reads its bits least significant first within a byte, while the
// Huffman codes themselves are stored most significant bit first. Getting those
// two the wrong way round produces a stream that decodes for a while and then
// falls apart, which is the worst kind of wrong.
struct BitReader {
    const uint8_t* p = nullptr;
    size_t size = 0, pos = 0;
    uint32_t bitBuf = 0;
    int bitCount = 0;
    bool overrun = false;

    int bit() {
        if (bitCount == 0) {
            if (pos >= size) { overrun = true; return 0; }
            bitBuf = p[pos++];
            bitCount = 8;
        }
        const int b = (int)(bitBuf & 1u);
        bitBuf >>= 1;
        --bitCount;
        return b;
    }
    int bits(int n) {
        int v = 0;
        for (int i = 0; i < n; ++i) v |= bit() << i;
        return v;
    }
    void alignToByte() { bitBuf = 0; bitCount = 0; }
};

// Canonical Huffman, decoded one bit at a time against a count per length. It
// is slower than a lookup table and it is about thirty lines; for textures that
// are read once at load this is the right side of that trade.
struct Huffman {
    int count[16] = {};
    std::vector<int> symbol;

    void build(const uint8_t* lengths, int n) {
        memset(count, 0, sizeof(count));
        for (int i = 0; i < n; ++i) ++count[lengths[i]];
        count[0] = 0;
        int offs[16] = {};
        for (int len = 1; len < 16; ++len) offs[len] = offs[len - 1] + count[len - 1];
        symbol.assign((size_t)n, 0);
        for (int i = 0; i < n; ++i)
            if (lengths[i]) symbol[(size_t)offs[lengths[i]]++] = i;
    }

    int decode(BitReader& br) const {
        int code = 0, first = 0, index = 0;
        for (int len = 1; len < 16; ++len) {
            code |= br.bit();
            const int c = count[len];
            if (code - first < c) return symbol[(size_t)(index + (code - first))];
            index += c;
            first = (first + c) << 1;
            code <<= 1;
        }
        return -1;
    }
};

const int kLenBase[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,
                           67,83,99,115,131,163,195,227,258 };
const int kLenExtra[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
const int kDistBase[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,
                            1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
const int kDistExtra[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };

void buildFixedTables(Huffman& lit, Huffman& dist) {
    uint8_t l[288];
    for (int i = 0;   i < 144; ++i) l[i] = 8;
    for (int i = 144; i < 256; ++i) l[i] = 9;
    for (int i = 256; i < 280; ++i) l[i] = 7;
    for (int i = 280; i < 288; ++i) l[i] = 8;
    lit.build(l, 288);
    uint8_t d[30];
    for (int i = 0; i < 30; ++i) d[i] = 5;
    dist.build(d, 30);
}

uint32_t adler32(const uint8_t* data, size_t n) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < n; ++i) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

int paeth(int a, int b, int c) {
    const int p = a + b - c;
    const int pa = p > a ? p - a : a - p;
    const int pb = p > b ? p - b : b - p;
    const int pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc) return a;
    return (pb <= pc) ? b : c;
}

uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

} // namespace

// ---------------------------------------------------------------------------
bool inflateRaw(const uint8_t* data, size_t size, std::vector<uint8_t>& out, std::string& error) {
    error.clear();
    BitReader br;
    br.p = data; br.size = size;

    Huffman fixedLit, fixedDist;
    buildFixedTables(fixedLit, fixedDist);

    for (;;) {
        const int final = br.bit();
        const int type = br.bits(2);
        if (br.overrun) { error = "deflate: ran off the end of the stream"; return false; }

        if (type == 0) {
            br.alignToByte();
            if (br.pos + 4 > br.size) { error = "deflate: truncated stored block"; return false; }
            const uint32_t len = (uint32_t)br.p[br.pos] | ((uint32_t)br.p[br.pos + 1] << 8);
            const uint32_t nlen = (uint32_t)br.p[br.pos + 2] | ((uint32_t)br.p[br.pos + 3] << 8);
            br.pos += 4;
            if ((len ^ 0xFFFFu) != nlen) { error = "deflate: stored block length check failed"; return false; }
            if (br.pos + len > br.size) { error = "deflate: stored block past end"; return false; }
            out.insert(out.end(), br.p + br.pos, br.p + br.pos + len);
            br.pos += len;
        } else if (type == 1 || type == 2) {
            Huffman dynLit, dynDist;
            const Huffman* lit = &fixedLit;
            const Huffman* dist = &fixedDist;

            if (type == 2) {
                const int hlit  = br.bits(5) + 257;
                const int hdist = br.bits(5) + 1;
                const int hclen = br.bits(4) + 4;
                // The code lengths are themselves Huffman coded, and their own
                // lengths arrive in this deliberately scrambled order - the
                // common ones first, so the tail can be left off entirely.
                static const int kOrder[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
                uint8_t clen[19] = {};
                for (int i = 0; i < hclen; ++i) clen[kOrder[i]] = (uint8_t)br.bits(3);
                Huffman codeLen;
                codeLen.build(clen, 19);

                uint8_t lengths[320] = {};
                int i = 0;
                while (i < hlit + hdist) {
                    const int sym = codeLen.decode(br);
                    if (sym < 0 || br.overrun) { error = "deflate: bad code length symbol"; return false; }
                    if (sym < 16) {
                        lengths[i++] = (uint8_t)sym;
                    } else {
                        int repeat = 0;
                        uint8_t value = 0;
                        if (sym == 16) {
                            if (i == 0) { error = "deflate: repeat with nothing to repeat"; return false; }
                            value = lengths[i - 1];
                            repeat = 3 + br.bits(2);
                        } else if (sym == 17) {
                            repeat = 3 + br.bits(3);
                        } else {
                            repeat = 11 + br.bits(7);
                        }
                        if (i + repeat > hlit + hdist) { error = "deflate: code length run overflows"; return false; }
                        while (repeat--) lengths[i++] = value;
                    }
                }
                dynLit.build(lengths, hlit);
                dynDist.build(lengths + hlit, hdist);
                lit = &dynLit;
                dist = &dynDist;
            }

            for (;;) {
                const int sym = lit->decode(br);
                if (sym < 0 || br.overrun) { error = "deflate: bad literal/length symbol"; return false; }
                if (sym < 256) {
                    out.push_back((uint8_t)sym);
                } else if (sym == 256) {
                    break;
                } else {
                    const int li = sym - 257;
                    if (li >= 29) { error = "deflate: length symbol out of range"; return false; }
                    const int length = kLenBase[li] + br.bits(kLenExtra[li]);
                    const int di = dist->decode(br);
                    if (di < 0 || di >= 30) { error = "deflate: bad distance symbol"; return false; }
                    const size_t distance = (size_t)kDistBase[di] + (size_t)br.bits(kDistExtra[di]);
                    if (distance > out.size()) { error = "deflate: reference before the start"; return false; }
                    // Byte at a time on purpose: a run may overlap itself, which
                    // is how DEFLATE writes "repeat this one byte 100 times",
                    // and a memcpy would read what it has not written yet.
                    size_t src = out.size() - distance;
                    for (int k = 0; k < length; ++k) out.push_back(out[src + (size_t)k]);
                }
            }
        } else {
            error = "deflate: reserved block type";
            return false;
        }

        if (final) break;
    }
    return !br.overrun;
}

bool inflateZlib(const uint8_t* data, size_t size, std::vector<uint8_t>& out, std::string& error) {
    if (size < 6) { error = "zlib: stream too short"; return false; }
    const int cmf = data[0], flg = data[1];
    if ((cmf & 0x0F) != 8) { error = "zlib: not deflate"; return false; }
    if (((cmf << 8) | flg) % 31 != 0) { error = "zlib: header check failed"; return false; }
    if (flg & 0x20) { error = "zlib: preset dictionary not supported"; return false; }

    if (!inflateRaw(data + 2, size - 2, out, error)) return false;

    // The trailing checksum is the one thing that says the whole stream came
    // out right rather than merely plausibly. Worth the pass over the data.
    const uint32_t want = be32(data + size - 4);
    const uint32_t got = adler32(out.data(), out.size());
    if (want != got) { error = "zlib: checksum mismatch, the data decoded wrongly"; return false; }
    return true;
}

// ---------------------------------------------------------------------------
bool decodePng(const uint8_t* data, size_t size, PngImage& out, std::string& error) {
    error.clear();
    out = PngImage();

    static const uint8_t kMagic[8] = { 137, 'P', 'N', 'G', '\r', '\n', 26, '\n' };
    if (size < 8 || memcmp(data, kMagic, 8) != 0) { error = "png: not a PNG file"; return false; }

    int width = 0, height = 0, bits = 0, colourType = 0;
    std::vector<uint8_t> idat, palette, trns;
    bool sawIhdr = false;

    size_t pos = 8;
    while (pos + 8 <= size) {
        const uint32_t len = be32(data + pos);
        const char* tag = (const char*)data + pos + 4;
        const uint8_t* body = data + pos + 8;
        if (pos + 12 + (size_t)len > size) { error = "png: truncated chunk"; return false; }

        if (memcmp(tag, "IHDR", 4) == 0) {
            if (len < 13) { error = "png: short IHDR"; return false; }
            width  = (int)be32(body);
            height = (int)be32(body + 4);
            bits       = body[8];
            colourType = body[9];
            if (body[10] != 0) { error = "png: unknown compression method"; return false; }
            if (body[11] != 0) { error = "png: unknown filter method"; return false; }
            if (body[12] != 0) { error = "png: interlaced (Adam7) images are not supported"; return false; }
            sawIhdr = true;
        } else if (memcmp(tag, "PLTE", 4) == 0) {
            palette.assign(body, body + len);
        } else if (memcmp(tag, "tRNS", 4) == 0) {
            trns.assign(body, body + len);
        } else if (memcmp(tag, "IDAT", 4) == 0) {
            // Split across as many chunks as the encoder felt like; they
            // concatenate into ONE zlib stream, not one per chunk.
            idat.insert(idat.end(), body, body + len);
        } else if (memcmp(tag, "IEND", 4) == 0) {
            break;
        }
        pos += 12 + (size_t)len;     // length + tag + body + CRC
    }

    if (!sawIhdr) { error = "png: no IHDR"; return false; }
    if (width <= 0 || height <= 0) { error = "png: zero sized"; return false; }
    if (idat.empty()) { error = "png: no image data"; return false; }
    if (bits != 8 && bits != 16) {
        error = "png: only 8 and 16 bit samples are supported";
        return false;
    }

    int channels = 0;
    switch (colourType) {
        case 0: channels = 1; break;    // grey
        case 2: channels = 3; break;    // rgb
        case 3: channels = 1; break;    // palette index
        case 4: channels = 2; break;    // grey + alpha
        case 6: channels = 4; break;    // rgba
        default: error = "png: unknown colour type"; return false;
    }
    if (colourType == 3 && bits != 8) {
        error = "png: palette images narrower than 8 bits are not supported";
        return false;
    }
    if (colourType == 3 && palette.size() < 3) { error = "png: palette image with no PLTE"; return false; }

    std::vector<uint8_t> raw;
    raw.reserve((size_t)width * (size_t)height * (size_t)channels * (size_t)(bits / 8) + (size_t)height);
    if (!inflateZlib(idat.data(), idat.size(), raw, error)) return false;

    const size_t sampleBytes = (size_t)(bits / 8);
    const size_t pixelBytes = (size_t)channels * sampleBytes;   // also the filter's left offset
    const size_t rowBytes = (size_t)width * pixelBytes;
    if (raw.size() < (rowBytes + 1) * (size_t)height) {
        error = "png: decompressed data is shorter than the image";
        return false;
    }

    // Unfilter in place, row by row. Every filter refers to the row ABOVE as it
    // has already been reconstructed, so this cannot be done in any other order.
    std::vector<uint8_t> img((size_t)height * rowBytes);
    for (int y = 0; y < height; ++y) {
        const uint8_t filter = raw[(rowBytes + 1) * (size_t)y];
        const uint8_t* src = &raw[(rowBytes + 1) * (size_t)y + 1];
        uint8_t* dst = &img[rowBytes * (size_t)y];
        const uint8_t* up = (y > 0) ? &img[rowBytes * (size_t)(y - 1)] : nullptr;

        for (size_t i = 0; i < rowBytes; ++i) {
            const int a = (i >= pixelBytes) ? dst[i - pixelBytes] : 0;   // left
            const int b = up ? up[i] : 0;                                // above
            const int c = (up && i >= pixelBytes) ? up[i - pixelBytes] : 0;
            int v = src[i];
            switch (filter) {
                case 0: break;
                case 1: v += a; break;
                case 2: v += b; break;
                case 3: v += (a + b) / 2; break;
                case 4: v += paeth(a, b, c); break;
                default: error = "png: unknown row filter"; return false;
            }
            dst[i] = (uint8_t)(v & 0xFF);
        }
    }

    // ---- to RGBA8 ----
    out.width = width;
    out.height = height;
    out.srcChannels = (colourType == 3) ? 3 : channels;
    out.srcBits = bits;
    out.hasAlpha = (colourType == 4 || colourType == 6 || (colourType == 3 && !trns.empty()));
    out.rgba.assign((size_t)width * (size_t)height * 4, 255);

    for (size_t i = 0; i < (size_t)width * (size_t)height; ++i) {
        const uint8_t* p = &img[i * pixelBytes];
        uint8_t* q = &out.rgba[i * 4];
        // 16 bit samples are big endian in the file. Taking the high byte alone
        // would be a truncation and is off by one against every other decoder
        // on about seven per cent of pixels; scaling and rounding costs nothing
        // here and makes this agree with them exactly, which is worth rather
        // more than the accuracy itself.
        auto sample = [&](int c) -> uint8_t {
            const uint8_t* s = p + (size_t)c * sampleBytes;
            if (sampleBytes == 1) return *s;
            const uint32_t v = ((uint32_t)s[0] << 8) | s[1];
            return (uint8_t)((v * 255u + 32767u) / 65535u);
        };

        switch (colourType) {
            case 0: q[0] = q[1] = q[2] = sample(0); break;
            case 2: q[0] = sample(0); q[1] = sample(1); q[2] = sample(2); break;
            case 4: q[0] = q[1] = q[2] = sample(0); q[3] = sample(1); break;
            case 6: q[0] = sample(0); q[1] = sample(1); q[2] = sample(2); q[3] = sample(3); break;
            case 3: {
                const size_t idx = (size_t)p[0];
                if (idx * 3 + 2 < palette.size()) {
                    q[0] = palette[idx * 3]; q[1] = palette[idx * 3 + 1]; q[2] = palette[idx * 3 + 2];
                }
                if (idx < trns.size()) q[3] = trns[idx];
                break;
            }
            default: break;
        }
    }
    return true;
}

bool decodeImage(const uint8_t* data, size_t size, PngImage& out, std::string& error) {
    static const uint8_t kPng[8] = { 137, 'P', 'N', 'G', '\r', '\n', 26, '\n' };
    if (size >= 8 && memcmp(data, kPng, 8) == 0) return decodePng(data, size, out, error);
    if (size >= 3 && data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
        return decodeJpeg(data, size, out, error);
    }
    error = "unrecognised image format";
    return false;
}

bool loadPng(const std::string& path, PngImage& out, std::string& error) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) { error = "png: cannot open " + path; return false; }
    const std::streamsize n = f.tellg();
    if (n <= 0) { error = "png: empty file " + path; return false; }
    f.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf((size_t)n);
    if (!f.read((char*)buf.data(), n)) { error = "png: cannot read " + path; return false; }
    if (!decodePng(buf.data(), buf.size(), out, error)) {
        error += "  (" + path + ")";
        return false;
    }
    return true;
}

} // namespace pm
