// StoryPen.cpp - see StoryPen.h.
#include "StoryPen.h"
#include <cstring>

namespace pm {
namespace {
// Five by seven, a row a number.
struct Glyph { char c; uint8_t row[7]; };
const Glyph kGlyphs[] = {
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } }, { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
    { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } }, { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } }, { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } }, { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } }, { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } }, { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } }, { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } }, { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } }, { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } }, { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } }, { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } }, { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } }, { 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 } }, { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } }, { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } }, { ',', { 0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08 } },
    { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C } }, { ':', { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 } }, { '\'', { 0x0C, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 } },
    { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } }, { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } }, { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F } }, { '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } }, { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } } };

// Something that belongs to each of them: legs, a proof mark, a key, a train, a book,
// a flower, a boat, a contract, a badge, a hat, a gavel; a plain head for a stranger.
struct Emblem { const char* row[9]; UiColor c; };
const Emblem kEmblems[(int)StoryWho::Count] = {
    { { ".........", ".##......", ".##......", ".##......", ".###.....", ".######..", ".#######.", ".........", ".#.#.#.#." }, { 0.80f, 0.86f, 0.94f } },
    { { "#######..", "#.....#..", "#.###.#..", "#.....#.#", "#.##..##.", "#....##..", "#...##...", "#..###...", "######..." }, { 0.98f, 0.80f, 0.40f } },
    { { "..###....", ".#...#...", ".#...#...", ".#...#...", "..###....", "...#.....", "...#.....", "...###...", "...##...." }, { 0.88f, 0.66f, 0.42f } },
    { { ".#######.", ".#.....#.", ".#.#.#.#.", ".#.....#.", ".#######.", ".##.#.##.", ".#######.", "..#...#..", ".#.....#." }, { 0.44f, 0.80f, 0.92f } },
    { { ".........", "###...###", "#..#.#..#", "#.#.#.#.#", "#..#.#..#", "#.#.#.#.#", "###.#.###", "...###...", "........." }, { 0.72f, 0.82f, 0.62f } },
    { { "...##....", ".##..##..", ".#.##.#..", ".##..##..", "...##....", "...#..#..", "..##.#...", "...##....", "...#....." }, { 0.96f, 0.52f, 0.58f } },
    { { "....#....", "....##...", "....###..", "....####.", "....#....", "#########", ".#######.", "..#####..", "........." }, { 0.52f, 0.70f, 0.98f } },
    { { "######...", "#....##..", "#.##..#..", "#.....#..", "#.###.#..", "#.....#..", "#..##.#..", "#.#..##..", "#######.." }, { 0.86f, 0.84f, 0.92f } },
    { { "....#....", "....#....", ".#######.", "..#####..", "..##.##..", "..#####..", ".##...##.", ".#.....#.", "........." }, { 0.56f, 0.66f, 0.96f } },
    { { ".........", "..#####..", "..#####..", "..#####..", "..#####..", "#########", ".........", "...###...", "........." }, { 0.66f, 0.68f, 0.70f } },
    { { "...##....", "..####...", ".####.#..", "..##.###.", "....###..", "...##.#..", "..##.....", ".##......", "##...####" }, { 0.84f, 0.70f, 0.96f } },
    { { ".........", "...###...", "..#####..", "..#####..", "...###...", ".........", "..#####..", ".#######.", ".#######." }, { 0.78f, 0.76f, 0.70f } },
    { { ".........", "...###...", "..#####..", "..#####..", "...###...", ".........", "..#####..", ".#######.", ".#######." }, { 0.70f, 0.78f, 0.74f } } };
}

UiColor StoryPen::colour(StoryWho who) { return kEmblems[(int)who].c; }

void StoryPen::ink(float x, float y, const std::string& t, const UiColor& c) {
    if (t.empty()) return;
    const std::wstring wide(t.begin(), t.end());
    ui.textAt(x, y, wide.c_str(), c);
    if (!m_marks) return;
    JobMark m;
    m.what = JobMark::Text; m.x0 = x; m.y0 = y; m.x1 = x + width(t); m.y1 = y + line; m.color = c; m.s = wide;
    m_marks->push_back(m);
}

void StoryPen::large(float x, float y, float high, const std::string& t, const UiColor& c) {
    const float q = high / 7.0f;
    for (char ch : t) {
        const char up = ch >= 'a' && ch <= 'z' ? (char)(ch - 32) : ch;
        for (const Glyph& g : kGlyphs) {
            if (g.c != up) continue;
            for (int r = 0; r < 7; ++r)
                for (int a = 0; a < 5;) {
                    int b = a;
                    while (b < 5 && (g.row[r] >> (4 - b) & 1)) ++b;
                    if (b > a) fill(x + q * (float)a, y + q * (float)r, q * (float)(b - a), q, c);
                    a = b + 1;
                }
            break;
        }
        x += 6.0f * q;
    }
}

float StoryPen::headline(float x, float y, float room, float high, int most, const std::string& t, const UiColor& c, bool centred, bool dry) {
    std::vector<std::string> l;
    for (;; high *= 0.92f) {
        const size_t n = (size_t)std::max((int)((room * 7.0f / high + 1.0f) / 6.0f), 1);
        l.clear();
        for (size_t at = 0; at < t.size();) {
            size_t cut = t.size() - at <= n ? t.size() : t.rfind(' ', at + n);
            if (cut == std::string::npos || cut <= at) { cut = t.size(); l.resize(99); }         // a word too wide: smaller
            l.push_back(t.substr(at, cut - at));
            at = cut + 1;
        }
        if ((int)l.size() <= most || high < 5.0f) break;
    }
    if (!dry)
        for (size_t i = 0; i < l.size(); ++i) large(centred ? x + 0.5f * (room - largeWidth(l[i], high)) : x, y + 1.3f * high * (float)i, high, l[i], c);
    return high * (1.3f * (float)l.size() - 0.3f);
}

void StoryPen::emblem(float x, float y, float size, StoryWho who) {
    const Emblem& e = kEmblems[(int)who];
    fill(x, y, size, size, UiColor(e.c.r * 0.22f, e.c.g * 0.22f, e.c.b * 0.22f, 0.95f));
    const float in = 0.14f * size, q = (size - 2.0f * in) / 9.0f;
    for (int r = 0; r < 9; ++r)
        for (int a = 0; a < 9;) {
            int b = a;
            while (b < 9 && e.row[r][b] == '#') ++b;
            if (b > a) fill(x + in + q * (float)a, y + in + q * (float)r, q * (float)(b - a), q, e.c);
            a = b + 1;
        }
}

void StoryPen::disc(float cx, float cy, float r, const UiColor& c) {
    const int n = std::min(std::max((int)(r * 0.8f), 5), 48);
    const float step = 2.0f * r / (float)n;
    for (int i = 0; i < n; ++i) {
        const float y = -r + step * ((float)i + 0.5f), half = std::sqrt(std::max(r * r - y * y, 0.0f));
        fill(cx - half, cy + y - 0.5f * step, 2.0f * half, step, c);
    }
}

void StoryPen::clock(float cx, float cy, float r, float hour, const UiColor& face, const UiColor& hands) {
    disc(cx, cy, r, hands);
    disc(cx, cy, 0.90f * r, face);
    for (int i = 0; i < 12; ++i) {
        const float a = (float)i * 0.5235988f, in = i % 3 ? 0.76f : 0.68f;
        stroke(cx + in * r * std::sin(a), cy - in * r * std::cos(a), cx + 0.84f * r * std::sin(a), cy - 0.84f * r * std::cos(a), hands, std::max(0.05f * r, 1.0f));
    }
    const float a = std::fmod(hour, 12.0f) * 0.5235988f, b = std::fmod(hour, 1.0f) * 6.2831853f;
    stroke(cx, cy, cx + 0.46f * r * std::sin(a), cy - 0.46f * r * std::cos(a), hands, std::max(0.09f * r, 1.5f));
    stroke(cx, cy, cx + 0.72f * r * std::sin(b), cy - 0.72f * r * std::cos(b), hands, std::max(0.06f * r, 1.0f));
}

std::vector<std::string> StoryPen::lines(const std::string& t, float room) const {
    std::vector<std::string> out;
    for (size_t at = 0; at <= t.size();) {
        const size_t end = std::min(t.find('\n', at), t.size());
        const std::vector<std::string> l = wrap(t.substr(at, end - at), room, 99);
        if (l.empty()) out.push_back("");
        out.insert(out.end(), l.begin(), l.end());
        at = end + 1;
    }
    return out;
}

} // namespace pm
