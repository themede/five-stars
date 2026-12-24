// image.cpp - see image.h.
#include "image.h"
#include "text.h"

bool writePng(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    static uint32_t crcT[256]; static bool init = false;
    if (!init) { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c&1 ? 0xedb88320u^(c>>1) : c>>1; crcT[n] = c; } init = true; }
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) { fprintf(stderr, "cannot write %s\n", path.c_str()); return false; }
    auto be = [](uint32_t v, uint8_t* b) { b[0]=(uint8_t)(v>>24); b[1]=(uint8_t)(v>>16); b[2]=(uint8_t)(v>>8); b[3]=(uint8_t)v; };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { uint8_t b[4]; be((uint32_t)d.size(),b); fwrite(b,1,4,f); fwrite(t,1,4,f); if (!d.empty()) fwrite(d.data(),1,d.size(),f); uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = crcT[(c^(uint8_t)t[i])&255]^(c>>8); for (uint8_t x : d) c = crcT[(c^x)&255]^(c>>8); be(c^0xffffffffu,b); fwrite(b,1,4,f); };
    const uint8_t sig[8] = {137,80,78,71,13,10,26,10}; fwrite(sig,1,8,f); std::vector<uint8_t> hd(13); be(w,&hd[0]); be(h,&hd[4]); hd[8]=8; hd[9]= ch==3?2:0; chunk("IHDR",hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h*(w*ch+1)); for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin()+(size_t)y*w*ch, px.begin()+(size_t)(y+1)*w*ch); }
    std::vector<uint8_t> z; z.reserve(raw.size()+raw.size()/60000*5+64); z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) { size_t n = std::min<size_t>(65535,raw.size()-o); z.push_back(o+n >= raw.size()); z.push_back(n&255); z.push_back((uint8_t)(n>>8)); z.push_back(~n&255); z.push_back((~n>>8)&255); z.insert(z.end(),raw.begin()+o,raw.begin()+o+n); for (size_t i = 0; i < n; ++i) { a = (a+raw[o+i])%65521; b2 = (b2+a)%65521; } o += n; }
    z.resize(z.size()+4); be((b2<<16)|a,&z[z.size()-4]); chunk("IDAT",z); chunk("IEND",{});
    const bool ok = !ferror(f);
    return fclose(f) == 0 && ok;
}

bool readBmp(const std::string& path, Image& out) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "rb") || !f) return false;
    uint8_t hd[54]; if (fread(hd,1,54,f) != 54 || hd[0] != 'B' || hd[1] != 'M') { fclose(f); return false; }
    auto le = [&](int o) { return (int32_t)(hd[o] | hd[o+1]<<8 | hd[o+2]<<16 | (uint32_t)hd[o+3]<<24); };
    int off = le(10), w = le(18), h = le(22), bpp = hd[28] | hd[29]<<8; bool flip = h > 0; h = std::abs(h);
    if (bpp != 24 && bpp != 32) { fclose(f); return false; }
    int bp = bpp/8, stride = (w*bp + 3) & ~3; std::vector<uint8_t> row(stride);
    out = Image(w, h, 3); fseek(f, off, SEEK_SET);
    for (int y = 0; y < h; ++y) {
        if (fread(row.data(),1,stride,f) != (size_t)stride) { fclose(f); return false; }
        uint8_t* d = out.at(0, flip ? h-1-y : y);
        for (int x = 0; x < w; ++x) { d[x*3] = row[x*bp+2]; d[x*3+1] = row[x*bp+1]; d[x*3+2] = row[x*bp]; }
    }
    fclose(f); return true;
}

Image resized(const Image& s, int w, int h) {
    Image o(w, h, s.ch);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        int x0 = x*s.w/w, x1 = std::max(x0+1, (x+1)*s.w/w), y0 = y*s.h/h, y1 = std::max(y0+1, (y+1)*s.h/h);
        for (int c = 0; c < s.ch; ++c) { uint32_t sum = 0; for (int j = y0; j < y1; ++j) for (int i = x0; i < x1; ++i) sum += s.at(i,j)[c]; o.at(x,y)[c] = (uint8_t)(sum / ((x1-x0)*(y1-y0))); }
    }
    return o;
}
void blit(Image& d, const Image& s, int x, int y) {
    for (int j = 0; j < s.h; ++j) for (int i = 0; i < s.w; ++i) {
        int X = x+i, Y = y+j; if (X < 0 || Y < 0 || X >= d.w || Y >= d.h) continue;
        for (int c = 0; c < d.ch; ++c) d.at(X,Y)[c] = s.at(i,j)[std::min(c, s.ch-1)];
    }
}
void label(Image& d, const char* t, int x, int y, int sc, const uint8_t rgb[3]) {
    int n = (int)strlen(t);
    for (int k = 0; k < n; ++k) {
        char ch = t[k]; if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        for (int gy = 0; gy < 7; ++gy) for (int gx = 0; gx < 5; ++gx) if (glyph(ch, gx, gy))
            for (int j = 0; j < sc; ++j) for (int i = 0; i < sc; ++i) { int X = x + (k*6+gx)*sc + i, Y = y + gy*sc + j; if (X >= 0 && Y >= 0 && X < d.w && Y < d.h) for (int c = 0; c < 3 && c < d.ch; ++c) d.at(X,Y)[c] = rgb[c]; }
    }
}
Image fitted(const Image& s, int w, int h, uint8_t bg) {
    Image o(w, h, 3, bg); if (!s.w || !s.h) return o;
    float k = std::min((float)w / s.w, (float)h / s.h); int W = std::max(1, (int)(s.w*k)), H = std::max(1, (int)(s.h*k));
    blit(o, (W == s.w && H == s.h) ? s : resized(s, W, H), (w - W)/2, (h - H)/2); return o;
}
Image Sheet::compose() const {
    int n = (int)tiles.size(), rows = (n + cols - 1)/std::max(1,cols), cap = 22, pad = 6;
    int W = cols*(tileW+pad) + pad, perLine = std::max(20, (W - 2*pad - 4) / 12);
    std::vector<std::pair<std::string,int>> lines;          // wrapped at spaces, continuation lines indented
    for (size_t i = 0; i < notes.size(); ++i) { int lv = i < noteLevel.size() ? noteLevel[i] : -2; std::string s = notes[i]; bool first = true;
        while (!s.empty()) { int room = first ? perLine : perLine - 4; if ((int)s.size() <= room) { lines.push_back({first ? s : "    " + s, lv}); break; }
            size_t cut = s.rfind(' ', room); if (cut == std::string::npos || cut < (size_t)room/2) cut = room;
            lines.push_back({first ? s.substr(0, cut) : "    " + s.substr(0, cut), lv}); s = s.substr(cut); while (!s.empty() && s[0] == ' ') s.erase(0, 1); first = false; } }
    int H = rows*(tileH+cap+pad) + pad + (int)lines.size()*16 + (lines.empty() ? 0 : 10);
    Image o(W, H, 3, 24); const uint8_t white[3] = {225,225,225};
    for (int i = 0; i < n; ++i) {
        int x = pad + (i%cols)*(tileW+pad), y = pad + (i/cols)*(tileH+cap+pad);
        const Image& t = tiles[i];
        Image s = (t.w == tileW && t.h == tileH) ? t : resized(t, tileW, tileH);
        blit(o, s, x, y + cap); label(o, captions[i].c_str(), x + 2, y + 4, 2, white);
    }
    int y = pad + rows*(tileH+cap+pad) + 6;
    static const uint8_t col[5][3] = {{150,150,150},{170,170,170},{110,200,120},{235,205,80},{250,95,85}};
    for (auto& l : lines) { label(o, l.first.c_str(), pad + 2, y, 2, col[std::max(-2, std::min(2, l.second)) + 2]); y += 16; }
    return o;
}
