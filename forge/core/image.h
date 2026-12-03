// image.h - 8-bit images in memory, PNG and BMP files, and the contact sheet.
#pragma once
#include "base.h"

struct Image {
    int w = 0, h = 0, ch = 3; std::vector<uint8_t> px;      // rows top to bottom
    Image() {}
    Image(int W, int H, int C = 3, uint8_t fill = 0) : w(W), h(H), ch(C), px((size_t)W*H*C, fill) {}
    uint8_t* at(int x, int y) { return &px[((size_t)y*w + x)*ch]; }
    const uint8_t* at(int x, int y) const { return &px[((size_t)y*w + x)*ch]; }
};

// PNG with stored (uncompressed) deflate blocks: fast to write, large on disk.
// ch 1 (grey) or 3 (RGB). Returns false if the file cannot be written.
bool writePng(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px);
inline bool writePng(const std::string& path, const Image& im) { return writePng(path, im.w, im.h, im.ch, im.px); }
// 24-bit BMP as written by Renderer::saveScreenshot; returns RGB, top row first.
bool readBmp(const std::string& path, Image& out);

// Box-filtered resize (shrinking) of an RGB image.
Image resized(const Image& src, int w, int h);
// Scaled to fit inside w x h keeping its shape, centred on a background of grey `bg`.
Image fitted(const Image& src, int w, int h, uint8_t bg = 24);
// Copies src into dst with its top-left corner at (x,y), clipped.
void blit(Image& dst, const Image& src, int x, int y);
// Pixel-font label, `scale` screen pixels per font cell, colour rgb.
void label(Image& dst, const char* text, int x, int y, int scale, const uint8_t rgb[3]);

// A contact sheet: tiles of equal size in rows, each with a caption, plus free
// text lines under the tiles, wrapped to the sheet's width. A line's level
// (noteLevel, parallel to notes, -2 when missing) colours it: 2 red, 1 yellow,
// 0 green, -1 grey. One PNG per check, always the same layout.
struct Sheet {
    int cols = 4, tileW = 480, tileH = 600;
    std::vector<Image> tiles; std::vector<std::string> captions; std::vector<std::string> notes; std::vector<int> noteLevel;
    void add(const Image& im, const std::string& caption) { tiles.push_back(im); captions.push_back(caption); }
    Image compose() const;
};
