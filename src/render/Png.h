// =============================================================================
//  Png.h - a PNG decoder, including the inflate it needs.
//
//  Why write one rather than link one: this engine has no third party code in
//  it at all, and the alternative was to make every texture go through an
//  offline conversion step before it could be looked at. A texture you have to
//  convert before you can see it is a texture you stop trying things with.
//
//  PNG rather than JPEG because a normal map cannot survive JPEG - the block
//  artifacts become creases in the lighting - and every library of scanned
//  surfaces offers PNG. JPEG would also be a far bigger decoder: Huffman plus
//  an inverse DCT plus chroma upsampling, against Huffman plus LZ77 here.
//
//  Supported: bit depths 8 and 16, colour types 0 (grey), 2 (RGB), 3 (palette,
//  8 bit indices), 4 (grey+alpha) and 6 (RGBA). Not supported: Adam7 interlace,
//  and palette indices narrower than 8 bits. Both are rejected with a message
//  rather than decoded wrongly.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

struct PngImage {
    int width  = 0;
    int height = 0;
    // Always RGBA8, whatever the file held: it is what the GPU wants, and a
    // caller that has to branch on the source layout will one day forget to.
    std::vector<uint8_t> rgba;

    // What the file actually was, for callers that care - a roughness map read
    // as greyscale should not be treated as if the author meant it to be
    // coloured, and a 16 bit source has been narrowed to 8.
    int  srcChannels = 0;
    int  srcBits     = 0;
    bool hasAlpha    = false;

    bool empty() const { return rgba.empty(); }
};

// Reads and decodes `path`. On failure `error` says why and the image comes
// back empty.
bool loadPng(const std::string& path, PngImage& out, std::string& error);

// The same from a buffer already in memory - for a .glb, where the image is
// embedded, and for tests.
bool decodePng(const uint8_t* data, size_t size, PngImage& out, std::string& error);

// Decode whatever this is, chosen by its magic bytes rather than by a file
// extension - an image embedded in a .glb has no name to go by. PNG and
// JPEG (SOI) both go through here.
bool decodeImage(const uint8_t* data, size_t size, PngImage& out, std::string& error);

// Baseline and progressive JPEG (src/render/Jpeg.cpp). Arithmetic / 12-bit
// are refused; chroma is bilinear-upsampled with JFIF siting.
bool decodeJpeg(const uint8_t* data, size_t size, PngImage& out, std::string& error);

// Raw DEFLATE (RFC 1951) and the zlib stream that wraps it (RFC 1950). Exposed
// because the glTF reader will want the second one for its own compressed
// buffers, and because a decoder this fiddly deserves to be testable on its own.
bool inflateRaw(const uint8_t* data, size_t size, std::vector<uint8_t>& out, std::string& error);
bool inflateZlib(const uint8_t* data, size_t size, std::vector<uint8_t>& out, std::string& error);

} // namespace pm
