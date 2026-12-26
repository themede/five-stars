#include "NyWagonKit.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
namespace nywagon {
using namespace nymesh;

// ------------------------------------------------------------------ outlines
float along(const std::vector<P2>& l, float z) {
    if (l.empty()) return 0.0f;
    if (z >= l.front().z) return l.front().y;
    for (size_t i = 0; i + 1 < l.size(); ++i)
        if (z <= l[i].z && z > l[i + 1].z) return lerpf(l[i].y, l[i + 1].y, (l[i].z - z) / (l[i].z - l[i + 1].z));
    return l.back().y;
}
// The same on the piece of the line that `mid` is on, so that both sides of a step are right.
static float onPiece(const std::vector<P2>& l, float z, float mid) {
    for (size_t i = 0; i + 1 < l.size(); ++i)
        if (mid <= l[i].z && mid > l[i + 1].z) return lerpf(l[i].y, l[i + 1].y, clampf((l[i].z - z) / (l[i].z - l[i + 1].z), 0.0f, 1.0f));
    return along(l, z);
}
float Shell::high() const {
    float h = 0.0f;
    for (const P2& p : top) h = std::max(h, p.y);
    return h;
}
float Shell::width(float z, float y) const {
    float w = wide;
    if (y < belt) {
        float low = belt - 0.1f;
        for (const P2& p : bottom) low = std::min(low, p.y);
        w -= tuck * sq(saturate((belt - y) / (belt - low)));
    } else if (lean > 0.0f) {
        const float t = saturate((y - belt) / std::max(high() - belt, 0.05f));
        w -= lean * t * (0.55f + 0.45f * t);
    }
    auto end = [&](float from, float loss) {
        if (loss <= 0.0f || from >= round) return;
        const float t = 1.0f - saturate(from / round);
        w -= loss * (1.0f - std::sqrt(std::max(1.0f - t * t, 0.0f)));
    };
    end(top.front().z - z, nose);
    end(z - top.back().z, tail);
    return std::max(w, 0.02f);
}

// Four corners of which two may be one.
static void patch4(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const float e = 1e-6f;
    const bool ab = lengthSq(a - b) < e, bc = lengthSq(b - c) < e, cd = lengthSq(c - d) < e, da = lengthSq(d - a) < e;
    const int same = (int)ab + (int)bc + (int)cd + (int)da;
    if (same > 1) return;
    if (ab) tri(m, out, a, c, d, col);
    else if (bc) tri(m, out, a, b, d, col);
    else if (cd) tri(m, out, a, b, c, col);
    else if (da) tri(m, out, a, b, c, col);
    // A bent one is cut along the diagonal that leaves both halves facing out.
    else if (dot(cross(b - a, c - a), out) * dot(cross(c - a, d - a), out) < 0.0f) facing(m, out, b, c, d, a, col);
    else facing(m, out, a, b, c, d, col);
}

void Kit::shell(const Shell& s) {
    SimpleMeshData& m = metal();
    const float zf = s.top.front().z, zb = s.top.back().z;
    std::vector<float> cut;
    for (const P2& p : s.top) cut.push_back(p.z);
    for (const P2& p : s.bottom) cut.push_back(clampf(p.z, zb, zf));
    if (s.nose > 0) for (float t : { .12f, .42f, 1.0f }) if (fine || t > .9f) cut.push_back(zf - s.round * t);
    if (s.tail > 0) for (float t : { .12f, .42f, 1.0f }) if (fine || t > .9f) cut.push_back(zb + s.round * t);
    const int arcs = fine ? 10 : 4;
    for (const Shell::Arch& a : s.arches)
        for (int i = 0; i <= arcs; ++i) cut.push_back(a.z + a.r * std::cos(PI * (float)i / (float)arcs));
    std::sort(cut.begin(), cut.end(), [](float a, float b) { return a > b; });
    cut.erase(std::unique(cut.begin(), cut.end(), [](float a, float b) { return a - b < 0.004f; }), cut.end());

    std::vector<float> level;
    for (const Shell::Band& b : s.bands) level.push_back(b.below);
    level.push_back(s.belt);
    if (fine && s.lean > 0.05f) level.push_back(lerpf(s.belt, s.high(), .5f));
    std::sort(level.begin(), level.end());
    level.erase(std::unique(level.begin(), level.end(), [](float a, float b) { return b - a < 0.01f; }), level.end());
    auto paint = [&](float y) {
        for (const Shell::Band& b : s.bands) if (y < b.below) return b.col;
        return s.col;
    };
    // Only what is up there is roof: a bonnet is painted like the rest.
    const float eaves = 0.75f * s.high();
    auto lidAt = [&](float y) { return s.roof.x >= 0.0f && y > eaves ? s.roof : s.col; };

    // An upright wall across the body: an end, or a step in the roof.
    auto wall = [&](float z, float y0, float y1, float face) {
        std::vector<float> y{ y0 };
        for (float l : level) if (l > y0 + .01f && l < y1 - .01f) y.push_back(l);
        y.push_back(y1);
        for (size_t i = 0; i + 1 < y.size(); ++i) {
            const float a = s.width(z, y[i]), b = s.width(z, y[i + 1]) - (i + 2 == y.size() ? s.crown : 0.0f);
            facing(m, Vec3(0, 0, face), Vec3(-a, y[i], z), Vec3(a, y[i], z), Vec3(b, y[i + 1], z), Vec3(-b, y[i + 1], z), paint(.5f * (y[i] + y[i + 1])));
        }
    };
    wall(zf, along(s.bottom, zf), s.top.front().y, 1.0f);
    wall(zb, along(s.bottom, zb), s.top.back().y, -1.0f);
    for (size_t i = 0; i + 1 < s.top.size(); ++i)
        if (s.top[i].z - s.top[i + 1].z < 0.004f && std::fabs(s.top[i].y - s.top[i + 1].y) > 0.01f)
            wall(s.top[i].z, std::min(s.top[i].y, s.top[i + 1].y), std::max(s.top[i].y, s.top[i + 1].y), s.top[i].y > s.top[i + 1].y ? -1.0f : 1.0f);

    for (size_t c = 0; c + 1 < cut.size(); ++c) {
        const float z[2] = { cut[c], cut[c + 1] }, mid = .5f * (z[0] + z[1]);
        float b[2], t[2];
        for (int i = 0; i < 2; ++i) {
            b[i] = onPiece(s.bottom, z[i], mid);
            t[i] = onPiece(s.top, z[i], mid);
            for (const Shell::Arch& a : s.arches)
                if (std::fabs(mid - a.z) < a.r) b[i] = std::max(b[i], a.y + std::sqrt(std::max(sq(a.r) - sq(z[i] - a.z), 0.0f)));
            b[i] = std::min(b[i], t[i] - .02f);
        }
        const float edge[2] = { std::max(t[0] - s.crown, b[0]), std::max(t[1] - s.crown, b[1]) };       // where the side ends
        std::vector<float> rows[2];
        for (int i = 0; i < 2; ++i) {
            rows[i].push_back(b[i]);
            for (float l : level) rows[i].push_back(clampf(l, b[i], edge[i]));
            rows[i].push_back(edge[i]);
        }
        for (float e : { -1.0f, 1.0f }) {
            auto at = [&](int i, float y, float in) { return Vec3(e * (s.width(z[i], y) - in), y, z[i]); };
            for (size_t r = 0; r + 1 < rows[0].size(); ++r)
                patch4(m, Vec3(e, 0, 0), at(0, rows[0][r], 0), at(1, rows[1][r], 0), at(1, rows[1][r + 1], 0), at(0, rows[0][r + 1], 0),
                       paint(.25f * (rows[0][r] + rows[1][r] + rows[0][r + 1] + rows[1][r + 1])));
            if (s.crown > 0.0f)
                patch4(m, Vec3(e, 1, 0), at(0, edge[0], 0), at(1, edge[1], 0), at(1, t[1], s.crown), at(0, t[0], s.crown), lidAt(.5f * (t[0] + t[1])));
        }
        const float w0 = s.width(z[0], t[0]) - s.crown, w1 = s.width(z[1], t[1]) - s.crown;
        const Vec3 up(0, z[0] - z[1], t[1] - t[0]);
        facing(m, up, Vec3(-w0, t[0], z[0]), Vec3(w0, t[0], z[0]), Vec3(w1, t[1], z[1]), Vec3(-w1, t[1], z[1]), std::fabs(up.z) > 1.2f * up.y ? paint(.5f * (t[0] + t[1])) : lidAt(.5f * (t[0] + t[1])));
        if (s.closed) {
            const float u0 = s.width(z[0], b[0]), u1 = s.width(z[1], b[1]);
            facing(m, Vec3(0, -(z[0] - z[1]), b[0] - b[1]), Vec3(-u0, b[0], z[0]), Vec3(u0, b[0], z[0]), Vec3(u1, b[1], z[1]), Vec3(-u1, b[1], z[1]), ink::black);
        }
    }
}

// ---------------------------------------------------------------- laid on it
void Kit::patch(const Shell& s, int side, P2 a, P2 b, P2 c, P2 d, const Vec3& col, float proud) {
    for (int e : { -1, 1 }) {
        if (side != 0 && side != e) continue;
        auto on = [&](const P2& p) { return Vec3((float)e * (s.width(p.z, p.y) + proud), p.y, p.z); };
        patch4(metal(), Vec3((float)e, 0, 0), on(a), on(b), on(c), on(d), col);
    }
}
void Kit::window(const Shell& s, int e, P2 a, P2 b, P2 c, P2 d) {
    const float r = .035f;
    if (fine) patch(s, e, { a.z + r, a.y - r }, { b.z - r, b.y - r }, { c.z - r, c.y + r }, { d.z + r, d.y + r }, ink::black, .006f);
    patch(s, e, a, b, c, d, ink::glass, fine ? .012f : .010f);
    // The sky in the upper corner of it.
    if (fine && a.z - b.z > .4f) patch(s, e, { lerpf(a.z, b.z, .12f), lerpf(a.y, d.y, .55f) }, { lerpf(a.z, b.z, .30f), lerpf(b.y, c.y, .55f) },
                   { lerpf(d.z, c.z, .62f), c.y - .03f }, { lerpf(d.z, c.z, .34f), d.y - .03f }, ink::glass * 1.9f, .015f);
}
void Kit::seam(const Shell& s, int e, float z, float y0, float y1) {
    if (fine) patch(s, e, { z + .007f, y0 }, { z - .007f, y0 }, { z - .007f, y1 }, { z + .007f, y1 }, ink::black, .004f);
}
void Kit::stripe(const Shell& s, int e, float z0, float z1, float y0, float y1, const Vec3& col) {
    // In pieces, to follow the ends round.
    const int n = fine ? 6 : 2;
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(z0, z1, (float)i / (float)n), b = lerpf(z0, z1, (float)(i + 1) / (float)n);
        patch(s, e, { a, y0 }, { b, y0 }, { b, y1 }, { a, y1 }, col, .006f);
    }
}
void Kit::slope(const Shell& s, P2 low, P2 high, float in, const Vec3& col, float proud) {
    const Vec3 out = normalizeSafe(Vec3(0, std::fabs(low.z - high.z), (high.y - low.y) * signf(low.z - high.z)), Vec3(0, 0, 1));
    const float a = s.width(low.z, low.y) - s.crown - in, b = s.width(high.z, high.y) - s.crown - in;
    facing(metal(), out, Vec3(-a, low.y, low.z) + out * proud, Vec3(a, low.y, low.z) + out * proud, Vec3(b, high.y, high.z) + out * proud, Vec3(-b, high.y, high.z) + out * proud, col);
}
void Kit::screen(const Shell& s, P2 low, P2 high, float in) {
    auto part_ = [&](float t) { return P2{ lerpf(low.z, high.z, t), lerpf(low.y, high.y, t) }; };
    if (fine) slope(s, part_(.02f), part_(.98f), in, ink::black, .006f);
    slope(s, part_(.09f), part_(.91f), in + .045f, ink::glass, .012f);
    if (!fine) return;
    const Vec3 out = normalizeSafe(Vec3(0, low.z - high.z, high.y - low.y), Vec3(0, 0, 1)) * .03f;
    const float w = s.width(low.z, low.y) - in;
    for (float x : { -.55f, .20f }) {
        const P2 a = part_(.05f), b = part_(.55f);
        bar(Vec3(x * w, a.y, a.z) + out, Vec3((x + .42f) * w, b.y, b.z) + out, .008f, ink::black, 4);
    }
}

// ------------------------------------------------------------------- letters
static const unsigned char* glyph(char c) {
    static const struct { char c; unsigned char r[7]; } font[] = {
        { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } }, { 'C', { 14, 17, 16, 16, 16, 17, 14 } },
        { 'D', { 30, 17, 17, 17, 17, 17, 30 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } }, { 'F', { 31, 16, 16, 30, 16, 16, 16 } },
        { 'G', { 14, 17, 16, 23, 17, 17, 15 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } }, { 'I', { 14, 4, 4, 4, 4, 4, 14 } },
        { 'J', { 7, 2, 2, 2, 2, 18, 12 } },      { 'K', { 17, 18, 20, 24, 20, 18, 17 } }, { 'L', { 16, 16, 16, 16, 16, 16, 31 } },
        { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', { 17, 25, 21, 19, 17, 17, 17 } }, { 'O', { 14, 17, 17, 17, 17, 17, 14 } },
        { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'Q', { 14, 17, 17, 17, 21, 18, 13 } }, { 'R', { 30, 17, 17, 30, 20, 18, 17 } },
        { 'S', { 15, 16, 16, 14, 1, 1, 30 } },   { 'T', { 31, 4, 4, 4, 4, 4, 4 } },       { 'U', { 17, 17, 17, 17, 17, 17, 14 } },
        { 'V', { 17, 17, 17, 17, 17, 10, 4 } },  { 'W', { 17, 17, 17, 21, 21, 27, 17 } }, { 'X', { 17, 17, 10, 4, 10, 17, 17 } },
        { 'Y', { 17, 17, 10, 4, 4, 4, 4 } },     { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },     { '0', { 14, 17, 19, 21, 25, 17, 14 } },
        { '1', { 4, 12, 4, 4, 4, 4, 14 } },      { '2', { 14, 17, 1, 6, 8, 16, 31 } },    { '3', { 30, 1, 1, 14, 1, 1, 30 } },
        { '4', { 2, 6, 10, 18, 31, 2, 2 } },     { '5', { 31, 16, 30, 1, 1, 17, 14 } },   { '6', { 14, 16, 16, 30, 17, 17, 14 } },
        { '7', { 31, 1, 2, 4, 8, 8, 8 } },       { '8', { 14, 17, 17, 14, 17, 17, 14 } }, { '9', { 14, 17, 17, 15, 1, 1, 14 } },
        { '-', { 0, 0, 0, 14, 0, 0, 0 } },       { '&', { 12, 18, 20, 8, 21, 18, 13 } },  { '+', { 0, 4, 4, 31, 4, 4, 0 } } };
    for (const auto& f : font) if (f.c == c) return f.r;
    return nullptr;
}
void Kit::letters(const Vec3& at, const Vec3& right, const Vec3& up, float size, const std::string& text, const Vec3& col, float room) {
    size = std::min(size, 7.0f * room / (float)(6 * text.size() - 1));
    const float cell = size / 7.0f, w = (float)(6 * text.size() - 1) * cell;
    const Vec3 out = cross(up, right);                    // left-handed: towards whoever reads it
    if (!fine) {
        // From far off a word is a paler bar.
        if (size < .16f) return;
        const Vec3 x = right * (.5f * w), y = up * (.32f * size);
        facing(metal(), out, at - x - y, at + x - y, at + x + y, at - x + y, col * .8f);
        return;
    }
    for (size_t i = 0; i < text.size(); ++i) {
        const unsigned char* g = glyph(text[i]);
        if (!g) continue;
        unsigned char left[7];
        for (int r = 0; r < 7; ++r) left[r] = g[r];
        for (int r = 0; r < 7; ++r)
            for (int c = 0; c < 5; ++c) {
                if (!(left[r] & (16 >> c))) continue;
                int c1 = c, r1 = r;
                while (c1 + 1 < 5 && (left[r] & (16 >> (c1 + 1)))) ++c1;
                unsigned char mask = 0;
                for (int k = c; k <= c1; ++k) mask = (unsigned char)(mask | (16 >> k));
                while (r1 + 1 < 7 && (left[r1 + 1] & mask) == mask) ++r1;
                for (int k = r; k <= r1; ++k) left[k] = (unsigned char)(left[k] & ~mask);
                const float x0 = -.5f * w + ((float)(6 * i) + (float)c) * cell, x1 = -.5f * w + ((float)(6 * i) + (float)c1 + 1.0f) * cell;
                const float y1 = (3.5f - (float)r) * cell, y0 = (2.5f - (float)r1) * cell;
                facing(metal(), out, at + right * x0 + up * y0, at + right * x1 + up * y0, at + right * x1 + up * y1, at + right * x0 + up * y1, col);
            }
    }
}
void Kit::sides(float x, float y, float z, float size, const std::string& text, const Vec3& col, float room) {
    for (float e : { -1.0f, 1.0f }) letters(Vec3(e * (x + .012f), y, z), Vec3(0, 0, e), Vec3(0, 1, 0), size, text, col, room);
}

// --------------------------------------------------------------- small things
void Kit::bar(const Vec3& a, const Vec3& b, float r, const Vec3& col, int n) {
    if (r < .02f || !fine) beam(metal(), a, b, r * .9f, col);
    else rod(metal(), a, b, r, r, col, n);
}
void Kit::bars(Vec3 a, Vec3 b, float r, const Vec3& col) {
    bar(a, b, r, col);
    a.x = -a.x; b.x = -b.x;
    bar(a, b, r, col);
}
void Kit::soft(const Vec3& c, const Vec3& h, float cut, const Vec3& col) {
    if (!fine) { nymesh::box(metal(), c, h, col); return; }
    const std::vector<Vec3> ring{ c + Vec3(h.x, 0, h.z - cut), c + Vec3(h.x - cut, 0, h.z), c + Vec3(-h.x + cut, 0, h.z), c + Vec3(-h.x, 0, h.z - cut),
                                  c + Vec3(-h.x, 0, -h.z + cut), c + Vec3(-h.x + cut, 0, -h.z), c + Vec3(h.x - cut, 0, -h.z), c + Vec3(h.x, 0, -h.z + cut) };
    prism(metal(), ring, c.y - h.y, c.y + h.y, col);
}
void Kit::mirror(float x, float y, float z, float high) {
    if (!fine) { pair(x + .17f, y, z + .08f, .09f, .5f * high, .04f, ink::black); return; }
    bars(Vec3(x - .02f, y + .42f * high, z), Vec3(x + .20f, y + .38f * high, z + .08f), .014f, ink::black);
    bars(Vec3(x - .02f, y - .42f * high, z), Vec3(x + .20f, y - .38f * high, z + .08f), .014f, ink::black);
    for (float e : { -1.0f, 1.0f }) {
        soft(Vec3(e * (x + .20f), y, z + .10f), Vec3(.095f, .5f * high, .045f), .03f, ink::black);
        facing(metal(), Vec3(0, 0, -1), Vec3(e * (x + .20f) - .075f, y - .43f * high, z + .052f), Vec3(e * (x + .20f) + .075f, y - .43f * high, z + .052f),
               Vec3(e * (x + .20f) + .075f, y + .43f * high, z + .052f), Vec3(e * (x + .20f) - .075f, y + .43f * high, z + .052f), Vec3(.38f, .42f, .46f));
    }
}
void Kit::plate(float y, float z, float face, const std::string& text) {
    if (!fine) return;
    box(0, y, z, .155f, .08f, .006f, Vec3(.60f, .48f, .16f));
    letters(Vec3(0, y, z + face * .010f), Vec3(-face, 0, 0), Vec3(0, 1, 0), .075f, text, ink::navy);
}
void Kit::grille(float y0, float y1, float half, float z, int n, const Vec3& frame) {
    box(0, .5f * (y0 + y1), z, half, .5f * (y1 - y0), .012f, ink::black);
    if (!fine) return;
    for (int i = 0; i < n; ++i) box(0, lerpf(y0, y1, ((float)i + .5f) / (float)n), z + .012f, half - .03f, .22f * (y1 - y0) / (float)n, .012f, frame);
    pair(half, .5f * (y0 + y1), z + .008f, .015f, .5f * (y1 - y0) + .015f, .016f, frame);
    for (float y : { y0, y1 }) box(0, y, z + .008f, half + .015f, .015f, .016f, frame);
}
void Kit::rung(float x0, float x1, float y, float z, const Vec3& col) {
    pair(.5f * (x0 + x1), y, z, .5f * std::fabs(x1 - x0), .018f, .13f, col);
}
void Kit::turned(const Vec3& c, const std::vector<Ring>& xr, const Vec3& col, int n) {
    // Turned about y, then laid on its side: y becomes x.
    SimpleMeshData& m = metal();
    const size_t from = m.verts.size();
    lathe(m, Vec3(), xr, col, n);
    for (size_t i = from; i < m.verts.size(); ++i) {
        SimpleVertex& v = m.verts[i];
        v.pos = Vec3(v.pos.y, -v.pos.x, v.pos.z) + c;
        v.nrm = Vec3(v.nrm.y, -v.nrm.x, v.nrm.z);
    }
}

void Kit::smooth(float crease) {
    const float close = std::cos(crease);
    for (SimpleMeshData* m : { &metal(), &cloth() }) {
        std::unordered_map<uint64_t, std::vector<uint32_t>> here;
        here.reserve(m->verts.size());
        auto key = [](const Vec3& p) {
            const auto q = [](float v) { return (uint64_t)(int64_t)std::lround(v * 2000.0f) & 0x1FFFFFull; };
            return q(p.x) | (q(p.y) << 21) | (q(p.z) << 42);
        };
        for (size_t i = 0; i < m->verts.size(); ++i) here[key(m->verts[i].pos)].push_back((uint32_t)i);
        std::vector<Vec3> to(m->verts.size());
        for (const auto& h : here)
            for (uint32_t i : h.second) {
                Vec3 sum;
                for (uint32_t k : h.second) if (dot(m->verts[i].nrm, m->verts[k].nrm) > close) sum += m->verts[k].nrm;
                to[i] = normalizeSafe(sum, m->verts[i].nrm);
            }
        for (size_t i = 0; i < to.size(); ++i) {
            SimpleVertex& v = m->verts[i];
            v.nrm = to[i];
            const Vec3 t(v.tan[0] / 127.0f, v.tan[1] / 127.0f, v.tan[2] / 127.0f), u = normalizeSafe(t - v.nrm * dot(t, v.nrm), t);
            v.tan[0] = (int8_t)std::lround(u.x * 127); v.tan[1] = (int8_t)std::lround(u.y * 127); v.tan[2] = (int8_t)std::lround(u.z * 127);
        }
    }
}

// -------------------------------------------------------------------- wheels
void wheel(Kit& k, float r, float w, Hub hub, const Vec3& paint) {
    const float h = .5f * w;
    if (hub == Hub::Spoked || hub == Hub::Moped || hub == Hub::Wood) {
        const bool wood = hub == Hub::Wood;
        const float t = wood ? .055f : hub == Hub::Moped ? .10f : .026f;
        const Vec3 tyre = wood ? ink::dark : ink::rubber, rim = wood ? paint : ink::silver;
        k.turned(Vec3(), { { r - t, -h }, { r - .25f * t, -h }, { r, -.4f * h }, { r, .4f * h }, { r - .25f * t, h }, { r - t, h }, { r - t, -h } }, tyre, 26);
        k.turned(Vec3(), { { r - t - .03f, -.7f * h }, { r - t + .002f, -.7f * h }, { r - t + .002f, .7f * h }, { r - t - .03f, .7f * h }, { r - t - .03f, -.7f * h } }, rim, 26);
        k.turned(Vec3(), { { 0, -1.5f * h }, { .035f + (wood ? .03f : 0), -1.4f * h }, { .035f + (wood ? .03f : 0), 1.4f * h }, { 0, 1.5f * h } }, wood ? ink::dark : ink::grey, 10);
        if (hub == Hub::Moped) {
            k.turned(Vec3(), { { .035f, .3f * h }, { r - t - .02f, .2f * h }, { r - t - .02f, -.2f * h }, { .035f, -.3f * h } }, paint, 14);
            return;
        }
        const int n = wood ? 12 : 14;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n, off = wood ? 0.0f : ((i & 1) ? .8f : -.8f) * h;
            const Vec3 d(0, std::sin(a), std::cos(a));
            beam(k.metal(), d * .03f + Vec3(off, 0, 0), d * (r - t - .02f), wood ? .017f : .0032f, wood ? paint : ink::chrome);
        }
        return;
    }
    const bool dual = hub == Hub::Dual, small = hub == Hub::Car || hub == Hub::Van;
    const float rim = r * (small ? .68f : .60f);
    // The tyre, with a groove round it; two of them side by side at the back of a lorry.
    const int sides = small ? 20 : dual ? 16 : 18;
    auto tyre = [&](float at, float half, bool hidden) {
        if (hidden) k.turned(Vec3(at, 0, 0), { { rim, -half }, { r - .02f, -half }, { r, -half + .03f }, { r, half } }, ink::rubber, sides);
        else k.turned(Vec3(at, 0, 0), { { rim, -half }, { r - .035f, -half }, { r, -half + .035f }, { r, half - .035f }, { r - .035f, half }, { rim, half }, { rim - .012f, half - .03f } }, ink::rubber, sides);
    };
    if (dual) { tyre(-.52f * h, .45f * h, true); tyre(.52f * h, .45f * h, false); } else tyre(0, h, false);
    k.turned(Vec3(), { { 0, -h + .02f }, { rim, -h + .02f } }, ink::black, 12);
    if (small) {
        k.turned(Vec3(), { { rim, h - .05f }, { rim - .03f, h - .015f }, { rim - .05f, h - .05f }, { rim - .05f, h - .07f }, { 0, h - .07f } }, ink::silver, 20);
        const int n = hub == Hub::Car ? 5 : 8;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n;
            const Vec3 d(0, std::sin(a), std::cos(a)), q(0, std::cos(a), -std::sin(a));
            block(k.metal(), d * (.5f * rim) + Vec3(h - .040f, 0, 0), Vec3(.016f, 0, 0), d * (.46f * rim), q * (hub == Hub::Car ? .034f : .020f), ink::chrome * .9f);
        }
        k.turned(Vec3(h, 0, 0), { { .06f, -.05f }, { .055f, -.005f }, { 0, 0.0f } }, ink::grey, 10);
        return;
    }
    // A pressed steel disc: deep in on the driven wheels, standing out on the front ones.
    const float hubOut = dual ? -.02f : h + .03f;
    if (dual) k.turned(Vec3(), { { rim, h - .02f }, { rim - .03f, h - .06f }, { rim - .045f, .05f }, { .16f, .02f }, { .15f, h - .06f }, { .11f, h - .02f }, { 0, h - .02f } }, paint, sides);
    else k.turned(Vec3(), { { rim, h - .02f }, { rim - .03f, h - .055f }, { .19f, h - .015f }, { .13f, h - .015f }, { .115f, hubOut }, { 0, hubOut + .01f } }, paint, sides);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 8.0f, at = dual ? .135f : .16f;
        const Vec3 d(0, std::sin(a) * at, std::cos(a) * at);
        rod(k.metal(), d + Vec3(h - .05f, 0, 0), d + Vec3(h + .008f, 0, 0), .013f, .013f, ink::grey, 5);
    }
}

// ---------------------------------------------------------------------- lamps
void lensOne(NyPart& p, const Vec3& c, float w, float h, const Vec3& out, const Vec3& col) {
    const Vec3 up = std::fabs(out.y) > .9f ? Vec3(0, 0, 1) : Vec3(0, 1, 0), x = normalize(cross(up, out)) * w, y = normalize(cross(out, x)) * h;
    facing(p.glow, out, c - x - y, c + x - y, c + x + y, c - x + y, col);
}
void lens(NyPart& p, float x, float y, float z, float w, float h, float face, const Vec3& col) {
    for (float e : { -1.0f, 1.0f }) lensOne(p, Vec3(e * x, y, z), w, h, Vec3(0, 0, face), col);
}
void lensBox(NyPart& p, const Vec3& c, const Vec3& h, const Vec3& col) { nymesh::box(p.glow, c, h, col); }

// ------------------------------------------------------------------------ cab
Shell cab(Kit& k, const Cab& c) {
    Shell s;
    const float screenFoot = c.front - c.bonnet, rake = c.bonnet > 0 ? .52f : .24f;
    if (c.bonnet > 0) s.top = { { c.front, c.hood - .22f }, { c.front - .10f, c.hood - .06f }, { screenFoot, c.sill + .02f }, { screenFoot - rake, c.head - .06f }, { screenFoot - rake - .22f, c.head }, { c.back, c.head } };
    else s.top = { { c.front, c.sill }, { c.front - rake, c.head - .10f }, { c.front - rake - .22f, c.head }, { c.back, c.head } };
    s.bottom = { { c.front, c.floor + .10f }, { c.front - .25f, c.floor }, { c.back, c.floor } };
    s.wide = c.wide; s.belt = c.sill - .08f; s.tuck = .04f; s.lean = .07f; s.crown = .045f;
    s.nose = c.bonnet > 0 ? .20f : .09f; s.round = c.bonnet > 0 ? .55f : .22f;
    s.arches = { { c.axle, c.wheel, c.wheel + .09f } };
    s.bands = { { c.floor + .16f, ink::dark }, { c.sill - .34f, c.low } };
    s.col = c.col;
    k.shell(s);
    k.screen(s, { screenFoot, c.sill + (c.bonnet > 0 ? .02f : .0f) }, { screenFoot - rake, c.head - (c.bonnet > 0 ? .06f : .10f) }, .02f);
    // Doors: a window each, the seams, the handle, the steps up.
    const float doorFront = std::min(screenFoot - .10f, c.axle - c.wheel - .02f + (c.bonnet > 0 ? .30f : .85f)), top = c.head - .20f;
    const float len = (doorFront - (c.back + .14f)) / (float)c.doors;
    for (int d = 0; d < c.doors; ++d) {
        const float zf = doorFront - len * (float)d, zb = zf - len + .06f, lean = d == 0 ? .20f : .0f;
        k.window(s, 0, { zf - .06f, c.sill }, { zb + .07f, c.sill }, { zb + .07f, top }, { zf - .06f - lean, top });
        k.seam(s, 0, zf, c.floor + .18f, c.sill + .05f);
        k.seam(s, 0, zb, c.floor + .18f, top + .08f);
        if (!k.fine) continue;
        for (float e : { -1.0f, 1.0f }) k.box(e * (s.width(zb, c.sill - .14f) + .018f), c.sill - .14f, zb + .16f, .014f, .018f, .07f, ink::black);
        k.patch(s, 0, { zf, c.floor + .172f }, { zb, c.floor + .172f }, { zb, c.floor + .185f }, { zf, c.floor + .185f }, ink::black, .004f);
    }
    return s;
}

// --------------------------------------------------------------------- people
void limb(Kit& k, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col) {
    if (k.fine) rod(k.cloth(), a, b, ra, rb, col, 8);
    else beam(k.cloth(), a, b, .45f * (ra + rb), col);
}
void figure(Kit& k, const Figure& f) { figureBody(k, f); figureHat(k, f); }
void figureBody(Kit& k, const Figure& f) {
    SimpleMeshData& m = k.cloth();
    const int rings = k.fine ? 7 : 3, round = k.fine ? 12 : 5;
    const float g = f.girth;
    const Vec3 up = normalizeSafe(f.chest - f.hip, Vec3(0, 1, 0)), fwd = normalizeSafe(cross(Vec3(1, 0, 0), up), Vec3(0, 0, 1));
    // The trunk: rings from the seat to the neck, wider across than deep.
    struct R { float t, x, z; };
    static const R ring[] = { { -.10f, .11f, .09f }, { -.02f, .165f, .125f }, { .25f, .150f, .115f }, { .62f, .185f, .130f }, { .92f, .200f, .115f }, { 1.08f, .13f, .085f }, { 1.17f, .060f, .060f } };
    const Vec3 spine = f.chest - f.hip;
    const int count = (int)(sizeof(ring) / sizeof(ring[0]));
    auto on = [&](int r, int i) {
        const float a = TWO_PI * (float)i / (float)round;
        return f.hip + spine * ring[r].t + Vec3(1, 0, 0) * (std::sin(a) * ring[r].x * g) + fwd * (std::cos(a) * ring[r].z * g);
    };
    const int step = k.fine ? 1 : 2;
    for (int r = 0; r + step < count; r += step)
        for (int i = 0; i < round; ++i) {
            const Vec3 a = on(r, i), b = on(r, i + 1), c = on(r + step, i + 1), d = on(r + step, i);
            facing(m, (a + b + c + d) * .25f - (f.hip + spine * (.5f * (ring[r].t + ring[r + step].t))), a, b, c, d, r < 1 ? f.trousers : f.coat);
        }
    limb(k, f.chest + spine * .10f, f.head - Vec3(0, .06f, 0), .052f, .048f, f.skin);
    if (k.fine || f.hatKind != 1) ball(m, f.head, Vec3(.078f, .112f, .098f), f.skin, rings, round);
    if (k.fine) ball(m, f.head + Vec3(0, -.015f, .098f), Vec3(.013f, .022f, .018f), f.skin, 4, 6);
    for (int s = 0; s < 2; ++s) {
        const float e = s ? 1.0f : -1.0f;
        const Vec3 shoulder = f.chest + spine * -.03f + Vec3(e * .195f * g, 0, 0), hand = f.hand[s];
        // The elbow: half way, out and down.
        const Vec3 way = hand - shoulder;
        const float gone = length(way), bend = std::sqrt(std::max(sq(.29f) - sq(.5f * gone), .0004f));
        const Vec3 off = normalizeSafe(Vec3(e * .55f, -1.0f, -.15f) - way * (dot(Vec3(e * .55f, -1.0f, -.15f), way) / std::max(dot(way, way), .01f)), Vec3(0, -1, 0));
        const Vec3 elbow = shoulder + way * .5f + off * bend;
        limb(k, shoulder, elbow, .058f * g, .046f, f.coat);
        limb(k, elbow, hand, .046f, .034f, f.coat);
        if (k.fine) { ball(m, shoulder, Vec3(.062f, .062f, .062f) * g, f.coat, 5, 8); ball(m, elbow, Vec3(.047f, .047f, .047f), f.coat, 5, 8); }
        if (k.fine) ball(m, hand + normalizeSafe(hand - elbow, Vec3(0, 0, 1)) * .035f, Vec3(.036f, .036f, .050f), f.skin, 5, 8);
        if (!f.legs) continue;
        const Vec3 hip = f.hip + Vec3(e * .095f * g, -.02f, 0), foot = f.foot[s], leg = foot - hip;
        const float run = length(leg), b2 = std::sqrt(std::max(sq(.44f) - sq(.5f * run), .0004f));
        const Vec3 want(e * .22f, .25f, 1.0f);
        const Vec3 fore = normalizeSafe(want - leg * (dot(want, leg) / std::max(dot(leg, leg), .01f)), Vec3(0, 0, 1));
        const Vec3 knee = hip + leg * .5f + fore * b2;
        limb(k, hip, knee, .082f * g, .058f, f.trousers);
        limb(k, knee, foot, .056f, .042f, f.trousers);
        if (k.fine) ball(m, knee, Vec3(.059f, .059f, .059f), f.trousers, 5, 8);
        if (k.fine) box(m, foot + Vec3(0, -.045f, .055f), Vec3(.044f, .038f, .125f), ink::black);
    }
}
void figureHat(Kit& k, const Figure& f) {
    SimpleMeshData& m = k.cloth();
    const int rings = k.fine ? 7 : 3, round = k.fine ? 12 : 5;
    switch (f.hatKind) {
    case 0: ball(m, f.head + Vec3(0, .028f, -.018f), Vec3(.086f, .100f, .098f), f.hat, rings, round); break;
    case 1:
        ball(m, f.head + Vec3(0, .02f, -.008f), Vec3(.128f, .142f, .148f), f.hat, rings, round);
        if (k.fine) block(m, f.head + Vec3(0, .012f, .125f), Vec3(.088f, 0, 0), Vec3(0, .040f, -.006f), Vec3(0, .002f, .018f), ink::glass);
        break;
    case 2:
        ball(m, f.head + Vec3(0, .070f, -.012f), Vec3(.098f, .072f, .138f), f.hat, rings, round);
        if (k.fine) for (float x : { -.045f, 0.0f, .045f }) box(m, f.head + Vec3(x, .134f - std::fabs(x) * .3f, -.012f), Vec3(.008f, .010f, .085f), ink::black);
        break;
    case 3:
        rod(m, f.head + Vec3(0, .075f, 0), f.head + Vec3(0, .088f, 0), .155f, .155f, f.hat, round);
        rod(m, f.head + Vec3(0, .088f, 0), f.head + Vec3(0, .265f, 0), .092f, .100f, f.hat, round);
        break;
    default:
        ball(m, f.head + Vec3(0, .062f, 0), Vec3(.118f, .085f, .132f), f.hat, rings, round);
        rod(m, f.head + Vec3(0, .058f, .02f), f.head + Vec3(0, .068f, .02f), .15f, .15f, f.hat, round);
    }
}
void legPieces(WagonModel& m, const Vec3& hip, float apart, const Vec3& foot, float rise, float reach, float b1, float b2, const Vec3& cloth, const Vec3& shoe) {
    for (int half = 0; half < 2; ++half) {
        WagonPiece p;
        p.move = half ? WagonMove::Lower : WagonMove::Upper;
        p.part.range = 120.0f;
        p.stick = WagonStick::Legs;
        p.at = { { hip + Vec3(-apart, 0, 0), false, PI }, { hip + Vec3(apart, 0, 0), false, 0.0f } };
        p.foot = foot; p.rise = rise; p.reach = reach; p.bone1 = b1; p.bone2 = b2;
        Kit k(p.part, true);
        if (half) {
            limb(k, Vec3(), Vec3(0, -b2, 0), .056f, .042f, cloth);
            box(k.cloth(), Vec3(0, -b2 - .035f, .055f), Vec3(.044f, .038f, .125f), shoe);
        } else {
            limb(k, Vec3(), Vec3(0, -b1, 0), .082f, .058f, cloth);
            ball(k.cloth(), Vec3(0, -b1, 0), Vec3(.059f, .059f, .059f), cloth, 5, 8);
        }
        k.smooth();
        m.pieces.push_back(std::move(p));
    }
}

// --------------------------------------------------------------------- maker
void Maker::wheels(const std::vector<float>& axles, float x, float width, Hub hub, WagonMove move, bool behind, const Vec3& paint, float r) {
    if (r <= 0.0f) r = size.wheel;
    WagonPiece p;
    p.move = move;
    p.behind = behind;
    p.part.range = 260.0f;
    p.at.clear();
    const bool middle = x <= 0.0f;                         // one wheel, not a pair
    const float in = middle ? 0.0f : x - .5f * width;
    for (float z : axles) {
        p.at.push_back({ Vec3(in, r, z), false, 0.0f });
        if (!middle) p.at.push_back({ Vec3(-in, r, z), true, 0.0f });
    }
    Kit k(p.part, true);
    wheel(k, r, width, hub, paint);
    k.smooth(.5f);
    m.pieces.push_back(std::move(p));

    SimpleMeshData& far_ = (behind ? m.farTrailer : m.whole).of(NySkin::Metal);
    const int n = axles.size() * (behind ? 2 : 1) > 1 ? 7 : 9;
    const bool open = hub == Hub::Spoked || hub == Hub::Wood;
    for (float z : axles)
        for (float e : { -1.0f, 1.0f }) {
            if (middle && e < 0) continue;
            for (int i = 0; i < n; ++i) {
                const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
                const Vec3 u(0, std::sin(a), std::cos(a)), v(0, std::sin(b), std::cos(b)), c(e * (in + .5f * width), r, z), in2(-e * width, 0, 0);
                if (open) {
                    for (float f : { 1.0f, -1.0f }) facing(far_, Vec3(f, 0, 0), c + u * (.86f * r), c + v * (.86f * r), c + v * r, c + u * r, ink::rubber);
                    continue;
                }
                tri(far_, Vec3(e, 0, 0), c, c + u * (.58f * r), c + v * (.58f * r), paint * .7f);
                facing(far_, Vec3(e, 0, 0), c + u * (.58f * r), c + v * (.58f * r), c + v * r, c + u * r, ink::rubber);
                if (middle) facing(far_, Vec3(-e, 0, 0), c + in2 + u * (.1f * r), c + in2 + v * (.1f * r), c + in2 + v * r, c + in2 + u * r, ink::rubber);
                facing(far_, u + v, c + u * r, c + v * r, c + v * r + in2, c + u * r + in2, ink::rubber);
            }
        }
}
void Maker::lights(const Lights& l) {
    const bool one = l.single;
    auto put = [&](NyPart& p, float x, float y, float z, float w, float h, float face, const Vec3& col) {
        if (one) lensOne(p, Vec3(0, y, z), w, h, Vec3(0, 0, face), col); else lens(p, x, y, z, w, h, face, col);
    };
    lamps(WagonMove::Head, [&](NyPart& p) {
        put(p, l.headX, l.headY, l.headZ, l.w, l.h, 1, ink::lampWhite);
        put(p, l.tailX, l.tailY, l.tailZ, .8f * l.w, .7f * l.h, -1, ink::lampRed * .5f);
    });
    lamps(WagonMove::Brake, [&](NyPart& p) { put(p, l.tailX, l.tailY + (one ? 0.0f : 1.7f * l.h), l.tailZ, .8f * l.w, .7f * l.h, -1, ink::lampRed); });
    for (float e : { -1.0f, 1.0f })
        lamps(e < 0 ? WagonMove::Left : WagonMove::Right, [&](NyPart& p) {
            const float x = l.headX + l.w + .06f, xb = one ? .12f : l.tailX;
            lensOne(p, Vec3(e * std::min(x, size.wide - .05f), l.headY, l.headZ + .003f), .05f, .7f * l.h, Vec3(0, 0, 1), ink::lampAmber);
            lensOne(p, Vec3(e * xb, l.tailY - (one ? 0.0f : 1.7f * l.h), l.tailZ), one ? .035f : .7f * l.w, .5f * l.h, Vec3(0, 0, -1), ink::lampAmber);
        });
}

} // namespace nywagon

// ============================================================ public functions
WagonModel makeWagon(WagonKind kind, int look) {
    using namespace nywagon;
    WagonModel model;
    model.whole.range = model.farTrailer.range = 420.0f;
    Maker m{ model, wagonSize(kind), ((look % wagon::kLooks) + wagon::kLooks) % wagon::kLooks, {} };
    static void (*const make[kWagonKinds])(Maker&) = { boxLorry, refuse, fireEngine, ambulance, patrolCar, patrolVan, artic, tanker, flatbed, mixer,
                                                       tow, sweeper, foodTruck, schoolBus, coach, motorcycle, scooter, courier, pedicab, carriage };
    make[(int)kind](m);
    const std::vector<Maker::Sitting> people = m.people;
    for (const Maker::Sitting& s : people) for (int hat = 0; hat < 2; ++hat) {
        WagonPiece& p = m.piece(s.move, [&](Kit& k) { if (hat) figureHat(k, s.as); else figureBody(k, s.as); }, 200.0f);
        p.absent = s.absent;
        p.stick = hat ? WagonStick::Hat : WagonStick::Body;
        p.who = std::make_shared<const WagonSitter>(s.who);
    }
    for (NyPart* f : { &model.whole, &model.farTrailer }) { Kit k(*f, false); k.smooth(); }
    return model;
}
size_t WagonModel::nearTris() const {
    // What is there only while the work goes on is never there with what is not.
    size_t n = 0, resting = 0, working = 0;
    for (const WagonPiece& p : pieces) (p.move != WagonMove::Aside ? n : p.absent ? resting : working) += p.part.tris() * p.at.size();
    return n + std::max(resting, working);
}
size_t WagonModel::farTris() const {
    size_t n = whole.tris() + farTrailer.tris();
    for (const WagonPiece& p : pieces) if (p.always) n += p.part.tris() * p.at.size();
    return n;
}

static Quat attitude(float yaw, float pitch, float lean) { return Quat::rotY(yaw) * Quat::rotX(-pitch) * Quat::rotZ(-lean); }
Mat4 wagonAt(const WagonState& s) { return matFromQuatPos(attitude(s.yaw, s.pitch, s.lean), s.pos); }
Mat4 wagonTrailerAt(const WagonState& s) { return matFromQuatPos(attitude(s.tyaw, s.tpitch, 0.0f), s.tpos); }

void poseWagon(const WagonPiece& p, const WagonState& s, std::vector<Mat4>& out) {
    const Quat q = p.behind ? attitude(s.tyaw, s.tpitch, 0.0f) : attitude(s.yaw, s.pitch, s.lean);
    const Vec3 o = p.behind ? s.tpos : s.pos;
    const bool blink = std::fmod(s.clock, .74f) < .40f;
    switch (p.move) {
    case WagonMove::Head:   if (!s.lamps) return; break;
    case WagonMove::Brake:  if (!s.brake) return; break;
    case WagonMove::Left:   if (!s.left || !blink) return; break;
    case WagonMove::Right:  if (!s.right || !blink) return; break;
    case WagonMove::FlashA: if (!s.flash || wagonFlash(s.clock) != 1) return; break;
    case WagonMove::FlashB: if (!s.flash || wagonFlash(s.clock) != 2) return; break;
    case WagonMove::Aside:  if ((s.work > 0.02f) == p.absent) return; break;
    default: break;
    }
    const float w = smoothstep01(s.work);
    for (const WagonMount& mount : p.at) {
        const Quat turned = mount.flip ? Quat::rotY(PI) : Quat();
        Vec3 at = mount.pos;
        Quat r = turned;
        switch (p.move) {
        case WagonMove::Steer: r = Quat::rotY(s.steer) * turned * Quat::rotX(mount.flip ? -s.spin : s.spin); break;
        case WagonMove::Roll:  r = turned * Quat::rotX(mount.flip ? -s.spin : s.spin); break;
        case WagonMove::Fork:  r = Quat::rotY(s.steer); break;
        case WagonMove::Drum:  r = turned * Quat::axisAngle(normalizeSafe(p.axis, Vec3(1, 0, 0)), s.turn * (p.to != 0.0f ? p.to : 1.0f) + mount.phase); break;
        case WagonMove::Hinge: r = turned * Quat::axisAngle(normalizeSafe(p.axis, Vec3(1, 0, 0)), lerpf(p.from, p.to, w)); break;
        case WagonMove::Slide: at += p.axis * lerpf(p.from, p.to, w); break;
        case WagonMove::Ladder: {
            // Up first, then round, then out.
            const float up = smoothstep01(s.work / .45f), round = smoothstep01((s.work - .2f) / .45f), run = smoothstep01((s.work - .5f) / .5f);
            r = Quat::rotY(.75f * round) * Quat::rotX(-1.08f * up);
            at += rotate(r, Vec3(0, 0, p.from * p.to * run));
            break;
        }
        case WagonMove::Upper: case WagonMove::Lower: {
            const float a = mount.phase - s.turn;
            const Vec3 hip = mount.pos;
            Vec3 foot(hip.x, p.foot.y + p.rise * std::sin(a), p.foot.z + p.reach * std::cos(a));
            if (p.ground) foot.y = std::max(foot.y, p.foot.y);
            Vec3 d = foot - hip;
            const float far_ = p.bone1 + p.bone2 - .004f, len = clampf(length(d), std::fabs(p.bone1 - p.bone2) + .01f, far_);
            d = normalizeSafe(d, Vec3(0, -1, 0));
            const float k = (sq(p.bone1) - sq(p.bone2) + sq(len)) / (2.0f * len), h = std::sqrt(std::max(sq(p.bone1) - sq(k), 0.0f));
            const Vec3 knee = hip + d * k + Vec3(0, d.z, -d.y) * (h * p.knee);
            const Vec3 way = p.move == WagonMove::Upper ? knee - hip : hip + d * len - knee;
            r = Quat::rotX(std::atan2(-way.z, -way.y));
            at = p.move == WagonMove::Upper ? hip : knee;
            break;
        }
        default: break;
        }
        Mat4 t = matFromQuatPos(q * r, o + rotate(q, at));
        if (p.move == WagonMove::Shutter) t = matScale(Vec3(1, lerpf(1.0f, .06f, w), 1)) * t;
        out.push_back(t);
    }
}

void poseWagonWith(const std::vector<const WagonPiece*>& pieces, const WagonState& s, WagonKind kind, int look, uint32_t seed, float away, const WagonSomeone& someone,
                   const std::function<void(size_t, const std::vector<Mat4>&)>& add) {
    static std::vector<std::vector<Mat4>> all;
    if (all.size() < pieces.size()) all.resize(pieces.size());
    bool pedals = false, real = false, bare = false;
    Mat4 hat;
    for (size_t i = 0; i < pieces.size(); ++i) {
        const WagonPiece& p = *pieces[i];
        std::vector<Mat4>& at = all[i];
        at.clear();
        poseWagon(p, s, at);
        if (!someone || at.empty() || !p.who) continue;
        if (p.stick == WagonStick::Body) {
            real = someone({ *p.who, s, kind, look, seed + 97u * (uint32_t)p.who->part, away }, hat, bare);
            pedals |= real && p.who->pedals;
            if (real) at.clear();
        } else if (real) {                                        // the piece before this one was its body
            if (bare || !p.who->hat) at.clear(); else at.assign(1, hat);
        }
    }
    for (size_t i = 0; i < pieces.size(); ++i) {
        if (pedals && pieces[i]->stick == WagonStick::Legs) all[i].clear();
        add(i, all[i]);
    }
}

} // namespace pm
