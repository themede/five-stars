// NyElevated.cpp - the plan of the elevated railway, its viaduct and its track.
// The stations are in NyElevatedStation.cpp, the trains in NyElevatedTrain.cpp.
#include "NyElevated.h"
#include "NyElevatedKit.h"
#include "Roads.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm { namespace nyel {
using namespace nymesh;
using namespace paint;

// ================================ shapes =====================================
void bar(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& x, const Vec3& y, const Vec3& col) {
    facing(m, x, a + x - y, b + x - y, b + x + y, a + x + y, col);
    facing(m, -x, a - x - y, b - x - y, b - x + y, a - x + y, col);
    facing(m, y, a + y - x, b + y - x, b + y + x, a + y + x, col);
    facing(m, -y, a - y - x, b - y - x, b - y + x, a - y + x, col);
}

void strap(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& w, const Vec3& col) {
    quad(m, a - w, b - w, b + w, a + w, col);
    quad(m, a + w, b + w, b - w, a - w, col);
}

void hoop(SimpleMeshData& m, const Vec3& c, const Vec3& u, const Vec3& v, float r, float a0, float a1, int parts, const Vec3& w, const Vec3& col) {
    auto at = [&](int i) { const float a = lerpf(a0, a1, (float)i / (float)parts); return c + u * (r * std::cos(a)) + v * (r * std::sin(a)); };
    for (int i = 0; i < parts; ++i) strap(m, at(i), at(i + 1), w, col);
}

// Letters on a grid of three by five points, a b c along the top to m n o along
// the bottom: each word is one stroke of the pen.
static const char* glyph(char c) {
    static const char* const alpha[26] = {
        "mdbfo gi", "amnlhg abfh", "cbdjno", "amnlfba", "camo gh", "cam gh", "cbdjnoih", "am co gi", "bn", "clnj",
        "am cgo", "amo", "maeco", "maoc", "bdjnlfb", "mabfhg", "bdjnlfb ko", "mabfhg ho", "cbdhlnm", "ac bn",
        "ajnlc", "anc", "amhoc", "ao cm", "ahc hn", "acmo" };
    static const char* const digit[10] = { "bdjnlfb", "dbn mo", "dbfmo", "achlnm", "agi co", "caghlnm", "cdjnlhg", "acn", "bdhfb hjnlh", "mlfbdhi" };
    if (c >= 'A' && c <= 'Z') return alpha[c - 'A'];
    if (c >= '0' && c <= '9') return digit[c - '0'];
    return "";
}

static float advance(char c) { return c == 'I' ? 0.42f : c == ' ' ? 0.55f : c == 'M' || c == 'W' ? 0.92f : 0.78f; }

float lettersWide(const char* text, float high) {
    float w = 0.0f;
    for (const char* p = text; *p; ++p) w += advance(*p) * high;
    return w;
}

void letters(SimpleMeshData& m, const char* text, const Vec3& c, const Vec3& out, float high, const Vec3& col) {
    const Vec3 up(0, 1, 0), right = cross(up, -out);
    const float pen = 0.075f * high;
    float x = -0.5f * lettersWide(text, high);
    for (const char* p = text; *p; ++p) {
        const float adv = advance(*p) * high, wide = adv - 0.24f * high;
        auto at = [&](char g) {
            const int i = g - 'a';
            return c + right * (x + 0.12f * high + 0.5f * wide * (float)(*p == 'I' ? 1 : i % 3)) + up * (high * (0.5f - 0.25f * (float)(i / 3)));
        };
        const char* s = glyph(*p);
        for (; s[0] && s[1]; ++s) {
            if (s[0] == ' ' || s[1] == ' ') continue;
            const Vec3 a = at(s[0]), b = at(s[1]), d = normalizeSafe(b - a, up), w = cross(out, d) * pen;
            facing(m, out, a - d * pen - w, b + d * pen - w, b + d * pen + w, a - d * pen + w, col);
        }
        x += adv;
    }
}

void railing(Kit& k, const Vec3& a, const Vec3& b, float high, float every, const Vec3& col) {
    const Vec3 up(0, 1, 0), d = b - a, flat = normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)), side = cross(up, flat);
    const int n = std::max(1, (int)std::lround(length(d) / every));
    SimpleMeshData& m = k.fine.at(a).of(NySkin::Metal);
    for (float y : { high, 0.12f }) bar(m, a + up * y, b + up * y, side * 0.03f, up * 0.03f, col);
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        bar(m, p, p + up * high, side * 0.025f, flat * 0.025f, col);
        if (i == n) break;
        // A saltire between the posts and a ring on every other one, the pattern of the whole line.
        const Vec3 q = lerp(a, b, (float)(i + 1) / (float)n);
        SimpleMeshData& c = k.close.at(a).of(NySkin::Metal);
        strap(c, p + up * 0.14f, q + up * (high - 0.02f), up * 0.018f, col);
        strap(c, p + up * (high - 0.02f), q + up * 0.14f, up * 0.018f, col);
        if (i & 1) hoop(c, (p + q) * 0.5f + up * (0.5f * high + 0.06f), flat, up, 0.13f, 0, TWO_PI, 6, up * 0.015f, col);
    }
}

void railingSolid(Kit& k, const Vec3& a, const Vec3& b, float high) {
    const int n = std::max(1, (int)std::ceil(std::fabs(b.y - a.y) / 0.8f));
    for (int i = 0; i < n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n), q = lerp(a, b, (float)(i + 1) / (float)n);
        const float lo = std::min(p.y, q.y), hi = std::max(p.y, q.y) + high;
        k.out.solid(Vec3(0.5f * (p.x + q.x), 0.5f * (lo + hi), 0.5f * (p.z + q.z)),
                    Vec3(std::max(0.5f * std::fabs(q.x - p.x), 0.04f), 0.5f * (hi - lo), std::max(0.5f * std::fabs(q.z - p.z), 0.04f)), Surface::Metal);
    }
}

void streetSign(int street, char* out, int n) {
    ny::streetName(street, out, n);
    for (; *out; ++out) *out = (char)std::toupper((unsigned char)*out);
}

// ================================= plan ======================================
static float kerb(int k) { return ny::wideStreet(k) ? 7.0f : 4.6f; }

Plan makePlan(const NewYork& city) {
    Plan p;
    // What already stands along the kerbs of the avenue: a column keeps off it.
    std::vector<Vec3> taken;
    auto note = [&](const Vec3& q) { if (std::fabs(std::fabs(q.x - kX) - kColumn) < 1.4f && q.z > kZ0 - 5 && q.z < kZ1 + 5) taken.push_back(q); };
    for (const NyBlock& b : city.blocks()) {
        if (std::fabs(b.px0 - kX) > 9.0f && std::fabs(b.px1 - kX) > 9.0f) continue;
        for (const CityLamp& l : b.lamps) note(l.pos);
        for (const NyTree& t : b.trees) note(t.pos);
        for (const CityFixture& f : b.fixtures) {
            if (f.kind == FixtureKind::Grate) continue;
            const float half = f.kind == FixtureKind::Cart || f.kind == FixtureKind::Newsstand ? 1.0f : 0.0f;
            note(f.base - Vec3(0, 0, half)); note(f.base + Vec3(0, 0, half));
        }
    }
    auto room = [&](float z) {
        float d = 9.0f;
        for (const Vec3& q : taken) d = std::min(d, std::fabs(q.z - z));
        return d;
    };
    // Bents stand three metres back from every street's kerb, so corners stay
    // open, and divide what is left between streets evenly.
    float from = kZ0 + 2.0f;
    for (int k = 1; k <= 14; ++k) {
        const bool last = k == 14;
        const float to = last ? kZ1 - 2.0f : ny::streetZ(k) - kerb(k) - 3.0f;
        const int n = std::max(1, (int)std::ceil((to - from) / 11.6f));
        for (int i = 0; i <= n; ++i) {
            const float z = lerpf(from, to, (float)i / (float)n);
            float best = z, most = -1.0f;
            for (int j = 0; j <= 20 && most < 1.0f; ++j) {
                const float at = z + (i == 0 && j ? 0.1f : (j & 1) ? 0.1f : -0.1f) * (float)j * (i == n ? -1.0f : 1.0f);
                if ((i == 0 && at < z) || (i == n && at > z)) continue;      // never nearer a street
                const float r = room(at);
                if (r > most) { most = r; best = at; }
            }
            p.bents.push_back(best);
            if (p.bents.size() > 1) p.spans.push_back({ p.bents[p.bents.size() - 2], best, i == 0, false });
        }
        if (!last) from = ny::streetZ(k) + kerb(k) + 3.0f;
    }
    for (const Station& s : kStation) {
        // The mezzanine hangs in the second bay north of the street, which leaves
        // the first for the stair up to it.
        StationPlan t{ s.street, s.z, 0, 0 };
        for (size_t i = 0; i + 1 < p.spans.size(); ++i)
            if (p.spans[i].street && p.spans[i].z0 < ny::streetZ(s.street) && p.spans[i].z1 > ny::streetZ(s.street)) {
                Span& bay = p.spans[i + 2];
                bay.mezz = true;
                t.mz0 = bay.z0 + 0.45f; t.mz1 = bay.z1 - 0.45f;
            }
        p.stations.push_back(t);
    }
    return p;
}

const std::vector<Signal>& signals() {
    static const std::vector<Signal> all = [] {
        std::vector<Signal> v;
        for (int i = 0; i + 1 < kStations; ++i) {
            const float a = kStation[i].z + kPlatformHalf + 3.0f, b = kStation[i + 1].z - kPlatformHalf - 3.0f;
            v.push_back({ a, 1 }); v.push_back({ lerpf(a, b, 0.55f), 1 });
            v.push_back({ b, -1 }); v.push_back({ lerpf(b, a, 0.55f), -1 });
        }
        return v;
    }();
    return all;
}

bool covers(float x, float z, float r) {
    const float d = std::fabs(x - kX);
    if (z < kZ0 - r || z > kZ1 + r) return false;
    if (d < kColumn + 0.4f + r) return true;
    // Where the bents stand moves a little with the street furniture, so the bay
    // of the stairs is given a metre either way.
    for (const Station& s : kStation) {
        const float a = ny::streetZ(s.street) + kerb(s.street);
        if (z > a + 2.0f - r && z < a + 36.0f + r && d < kStair1 + 0.3f + r) return true;
    }
    return false;
}

// ================================ viaduct ====================================
namespace {
const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

// A rivet head: four faces are enough to catch the light.
void rivet(SimpleMeshData& m, const Vec3& p, const Vec3& out, const Vec3& col) {
    const Vec3 u = std::fabs(out.y) > 0.9f ? X : Y, v = cross(out, u);
    const float r = 0.026f;
    const Vec3 tip = p + out * 0.02f, c[4] = { p + u * r, p + v * r, p - u * r, p - v * r };
    for (int i = 0; i < 4; ++i) tri(m, out + c[i] - p, tip, c[i], c[(i + 1) & 3], col);
}

struct Reach { float a, b; };

// A lattice girder along z: chords that carry, straps that only stiffen.
void lattice(Kit& k, float x, float z0, float z1, float top, float deep) {
    const Vec3 mid(x, top, 0.5f * (z0 + z1));
    SimpleMeshData& b = k.base.at(mid).of(NySkin::RivetPlate);
    const float lo = top - deep;
    bar(b, Vec3(x, top - 0.05f, z0), Vec3(x, top - 0.05f, z1), X * 0.15f, Y * 0.05f, kSteel);
    bar(b, Vec3(x, lo + 0.05f, z0), Vec3(x, lo + 0.05f, z1), X * 0.15f, Y * 0.05f, kSteel);
    SimpleMeshData& f = k.fine.at(mid).of(NySkin::Metal);
    // The outer pair keep one set of diagonals from afar; the rest is for the avenue.
    const bool outer = std::fabs(x - kX) > 2.0f;
    const int n = std::max(2, (int)std::lround((z1 - z0) / (deep * 1.25f)));
    for (int i = 0; i < n; ++i) {
        float a = lerpf(z0, z1, (float)i / (float)n), c = lerpf(z0, z1, (float)(i + 1) / (float)n);
        const bool up = (i & 1) != 0;
        if (!outer) { strap(f, Vec3(x, up ? lo + 0.09f : top - 0.09f, a), Vec3(x, up ? top - 0.09f : lo + 0.09f, c), Z * 0.055f, kSteel); continue; }
        if (up) std::swap(a, c);           // the drawn-always set zigzags, the other crosses it
        strap(b, Vec3(x + 0.02f, lo + 0.09f, a), Vec3(x + 0.02f, top - 0.09f, c), Z * 0.055f, kSteel);
        strap(f, Vec3(x - 0.02f, top - 0.09f, a), Vec3(x - 0.02f, lo + 0.09f, c), Z * 0.055f, kSteel);
    }
}

void column(Kit& k, float x, float z, float in) {
    const Vec3 foot(x, 0, z);
    SimpleMeshData& b = k.base.at(foot).of(NySkin::RivetPlate);
    const float y0 = 0.46f, mid = 0.5f * (y0 + kBentLow), h = 0.5f * (kBentLow - y0);
    for (int s : { -1, 1 }) bar(b, Vec3(x + 0.17f * (float)s, y0, z), Vec3(x + 0.17f * (float)s, kBentTop - 0.1f, z), X * 0.03f, Z * 0.19f, kSteel);
    box(k.base.at(foot).of(NySkin::BoardConcrete), Vec3(x, 0.2f, z), Vec3(0.34f, 0.23f, 0.34f), kConcrete);
    // Lacing between the two channels, back and front.
    SimpleMeshData& f = k.fine.at(foot).of(NySkin::RivetPlate);
    box(f, Vec3(x, y0 - 0.03f, z), Vec3(0.29f, 0.03f, 0.29f), kSteelDark);
    const int n = 8;
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(y0 + 0.35f, kBentLow - 0.3f, (float)i / (float)n), c = lerpf(y0 + 0.35f, kBentLow - 0.3f, (float)(i + 1) / (float)n);
        const float s = (i & 1) ? 1.0f : -1.0f;
        for (float w : { -0.17f, 0.17f }) strap(f, Vec3(x - 0.15f * s, a, z + w), Vec3(x + 0.15f * s, c, z + w), Y * 0.045f, kSteel);
    }
    for (float w : { -0.195f, 0.195f }) {
        const Vec3 o = Z * w;
        for (const Reach& e : { Reach{ y0, y0 + 0.4f }, Reach{ kBentLow - 0.36f, kBentLow } })
            facing(f, o, Vec3(x - 0.2f, e.a, z) + o, Vec3(x + 0.2f, e.a, z) + o, Vec3(x + 0.2f, e.b, z) + o, Vec3(x - 0.2f, e.b, z) + o, kSteel);
    }
    // The knee: a quarter ring into the cross girder, with a smaller ring in its corner.
    // Over the roadway from 7.2 in, so it starts above 5.5.
    const float r = 1.12f;
    const Vec3 c(x + in * (0.2f + r), kBentLow - r, z);
    hoop(f, c, X * -in, Y, r, 0.0f, HALF_PI, 5, Z * 0.09f, kSteel);
    SimpleMeshData& s = k.close.at(foot).of(NySkin::Metal);
    hoop(s, Vec3(x + in * 0.53f, kBentLow - 0.33f, z), X, Y, 0.27f, 0, TWO_PI, 8, Z * 0.05f, kSteel);
    for (int side : { -1, 1 })
        for (float w : { -0.13f, 0.13f }) {
            for (float y = 0.62f; y < 3.3f; y += y < 1.0f ? 0.18f : 0.52f) rivet(s, Vec3(x + 0.2f * (float)side, y, z + w), X * (float)side, kSteel);
            for (float y = kBentLow - 0.6f; y < kBentLow; y += 0.24f) rivet(s, Vec3(x + 0.2f * (float)side, y, z + w), X * (float)side, kSteel);
        }
    for (int side : { -1, 1 })
        for (float u : { -0.13f, 0.13f }) for (float y : { y0 + 0.08f, y0 + 0.32f, kBentLow - 0.28f, kBentLow - 0.08f })
            rivet(s, Vec3(x + u, y, z + 0.195f * (float)side), Z * (float)side, kSteel);
    k.out.solid(Vec3(x, mid - 0.23f, z), Vec3(0.24f, h + 0.23f, 0.24f), Surface::Metal);
}

void bent(Kit& k, float z) {
    for (int s : { -1, 1 }) column(k, kX + kColumn * (float)s, z, (float)-s);
    const Vec3 mid(kX, kBentTop, z);
    SimpleMeshData& b = k.base.at(mid).of(NySkin::RivetPlate);
    const float w = kColumn + 0.24f;
    for (float y : { kBentTop - 0.05f, kBentLow + 0.05f }) {
        bar(b, Vec3(kX - w, y, z), Vec3(kX + w, y, z), Z * 0.17f, Y * 0.05f, kSteel);
        for (int s : { -1, 1 }) facing(b, X * (float)s, Vec3(kX + w * (float)s, y - 0.05f, z - 0.17f), Vec3(kX + w * (float)s, y - 0.05f, z + 0.17f),
                                       Vec3(kX + w * (float)s, y + 0.05f, z + 0.17f), Vec3(kX + w * (float)s, y + 0.05f, z - 0.17f), kSteel);
    }
    SimpleMeshData& f = k.fine.at(mid).of(NySkin::Metal);
    const int n = 10;
    for (int i = 0; i < n; ++i) {
        const float a = kX + lerpf(-w, w, (float)i / (float)n), c = kX + lerpf(-w, w, (float)(i + 1) / (float)n);
        strap(f, Vec3(a, kBentLow + 0.1f, z + 0.03f), Vec3(c, kBentTop - 0.1f, z + 0.03f), X * 0.07f, kSteel);
        strap(f, Vec3(a, kBentTop - 0.1f, z - 0.03f), Vec3(c, kBentLow + 0.1f, z - 0.03f), X * 0.07f, kSteel);
    }
    // Where the track girders sit, plates take the load down through the lattice.
    for (float x : { -2.85f, -1.35f, 1.35f, 2.85f }) {
        strap(f, Vec3(kX + x, kBentLow + 0.1f, z), Vec3(kX + x, kBentTop - 0.1f, z), X * 0.13f, kSteel);
        box(f, Vec3(kX + x, 0.5f * (kGirderTop + kBentTop), z), Vec3(0.17f, 0.5f * (kGirderTop - kBentTop), 0.2f), kSteelDark);
    }
}

// The path a train takes over a crossover, from the west track to the east or back.
float swing(float z, float z0, float z1) { return kTrack * (2.0f * smoothstep01((z - z0) / (z1 - z0)) - 1.0f); }

// One running rail between two points: a foot and a head.
void rail(Kit& k, const Vec3& a, const Vec3& b) {
    const Vec3 mid = (a + b) * 0.5f, side = cross(Y, normalize(b - a));
    bar(k.base.at(mid).of(NySkin::Metal), a - Y * 0.03f, b - Y * 0.03f, side * 0.037f, Y * 0.03f, kRailHead);
    bar(k.close.at(mid).of(NySkin::Metal), a - Y * 0.10f, b - Y * 0.10f, side * 0.075f, Y * 0.042f, kRust);
}
}

void layViaduct(const Plan& plan, Kit& k) {
    for (float z : plan.bents) bent(k, z);
    for (const Span& s : plan.spans) {
        const Vec3 mid(kX, kGirderTop, 0.5f * (s.z0 + s.z1));
        SimpleMeshData& f = k.fine.at(mid).of(NySkin::Metal);
        if (s.mezz) {
            // Over a mezzanine the girders are shallow plates, for the headroom.
            for (float x : { -2.85f, -1.35f, 1.35f, 2.85f })
                bar(k.base.at(mid).of(NySkin::Brushed), Vec3(kX + x, 8.425f, s.z0), Vec3(kX + x, 8.425f, s.z1), X * 0.09f, Y * 0.225f, kSteel);
            continue;
        }
        const float deep = s.street ? 1.72f : 1.18f, low = kGirderTop - deep + 0.12f;
        for (float x : { -2.85f, -1.35f, 1.35f, 2.85f }) lattice(k, kX + x, s.z0, s.z1, kGirderTop, deep);
        // Flat crosses between the bottom chords against the sway of the trains,
        // and an upright frame where they meet.
        const int n = s.street ? 3 : 2;
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(s.z0, s.z1, (float)i / (float)n), c = lerpf(s.z0, s.z1, (float)(i + 1) / (float)n);
            strap(f, Vec3(kX - 2.8f, low, a), Vec3(kX + 2.8f, low, c), Z * 0.07f, kSteelDark);
            strap(f, Vec3(kX + 2.8f, low + 0.03f, a), Vec3(kX - 2.8f, low + 0.03f, c), Z * 0.07f, kSteelDark);
            if (i == 0) continue;
            for (float side : { -1.0f, 1.0f }) {
                strap(f, Vec3(kX + 1.35f * side, low, a), Vec3(kX + 2.85f * side, kGirderTop - 0.12f, a), Y * 0.05f, kSteelDark);
                strap(f, Vec3(kX + 2.85f * side, low, a), Vec3(kX + 1.35f * side, kGirderTop - 0.12f, a), Y * 0.05f, kSteelDark);
            }
            bar(f, Vec3(kX - 2.85f, low + 0.06f, a), Vec3(kX + 2.85f, low + 0.06f, a), Z * 0.05f, Y * 0.05f, kSteelDark);
        }
    }
    // The end of the deck at either terminal: a girder across it and a fence.
    for (float z : { kZ0, kZ1 }) {
        const float in = z < 0 ? 1.0f : -1.0f;
        bar(k.base.at(Vec3(kX, 0, z + in)).of(NySkin::Brushed), Vec3(kX - 4.3f, 8.45f, z + 0.1f * in), Vec3(kX + 4.3f, 8.45f, z + 0.1f * in), Z * 0.08f, Y * 0.2f, kSteel);
        for (float x : { -2.85f, -1.35f, 1.35f, 2.85f })
            bar(k.base.at(Vec3(kX, 0, z + in)).of(NySkin::Brushed), Vec3(kX + x, 8.42f, z), Vec3(kX + x, 8.42f, z + 2.4f * in), X * 0.09f, Y * 0.22f, kSteel);
        const Vec3 a(kX - 4.3f, kTieTop, z + 0.15f * in), b(kX + 4.3f, kTieTop, z + 0.15f * in);
        railing(k, a, b, 1.1f, 1.4f, kSteel);
        railingSolid(k, a, b, 1.1f);
    }
}

void layTrack(const Plan&, Kit& k) {
    uint32_t rng = 0x3A7Eu;
    auto rnd = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    // ---- ties, with daylight between them -----------------------------------
    for (float z = kZ0 + 0.4f; z < kZ1 - 0.2f; z += 0.72f) {
        const Vec3 col = kTie * (0.75f + 0.5f * rnd());
        const float lift = kTieTop - 0.105f;
        if (atCrossover(z, 1.5f)) { box(k.fine.at(Vec3(kX, 0, z)).of(NySkin::Wood), Vec3(kX, lift, z), Vec3(3.45f, 0.1f, 0.11f), col); continue; }
        SimpleMeshData& m = k.fine.at(Vec3(kX, 0, z)).of(NySkin::Wood);
        for (float s : { -1.0f, 1.0f }) {              // the end between the tracks is nobody's to see
            const Vec3 a(kX + s * (kTrack - 1.3f), lift, z), b(kX + s * (kTrack + 1.3f + 0.04f * rnd()), lift, z), v = Y * 0.1f, w = Z * 0.11f;
            bar(m, a, b, w, v, col);
            facing(m, X * s, b - w - v, b + w - v, b + w + v, b - w + v, col);
        }
    }
    // ---- everything that runs along the line, in lengths a patch can hold ----
    const float step = 20.0f;
    for (float a = kZ0 + 0.3f; a < kZ1 - 0.5f; a += step) {
        const float b = std::min(a + step, kZ1 - 0.3f), mid = 0.5f * (a + b);
        const Vec3 at(kX, 0, mid);
        for (float t : { -kTrack, kTrack }) {
            for (float g : { -0.75f, 0.75f }) rail(k, Vec3(kX + t + g, kRailY, a), Vec3(kX + t + g, kRailY, b));
            // Timbers bolted along the tie ends, to catch a derailed wheel.
            for (float g : { -1.18f, 1.18f })
                bar(k.fine.at(at).of(NySkin::Wood), Vec3(kX + t + g, kTieTop + 0.05f, a), Vec3(kX + t + g, kTieTop + 0.05f, b), X * 0.07f, Y * 0.055f, kTie * 1.25f);
        }
    }
    // The third rail runs in the middle, away from the platforms, and stops for
    // the crossovers.
    const float live[3][2] = { { kZ0 + 6.0f, kCrossover[0][0] - 2.0f }, { kCrossover[0][1] + 2.0f, kCrossover[1][0] - 2.0f }, { kCrossover[1][1] + 2.0f, kZ1 - 5.0f } };
    for (const auto& run : live)
        for (float a = run[0]; a < run[1] - 0.1f; a += step) {
            const float b = std::min(a + step, run[1]);
            const Vec3 at(kX, 0, 0.5f * (a + b));
            for (float x : { -0.52f, 0.52f }) {
                bar(k.fine.at(at).of(NySkin::Metal), Vec3(kX + x, kRailY + 0.05f, a), Vec3(kX + x, kRailY + 0.05f, b), X * 0.04f, Y * 0.05f, kRust * 1.6f);
                bar(k.fine.at(at).of(NySkin::Planks), Vec3(kX + x * 0.92f, kRailY + 0.20f, a), Vec3(kX + x * 0.92f, kRailY + 0.20f, b), X * 0.12f, Y * 0.02f, kPlank * 1.3f);
                for (float z = a + 1.0f; z < b; z += 2.5f) {
                    box(k.close.at(at).of(NySkin::Metal), Vec3(kX + x * 0.72f, kTieTop + 0.16f, z), Vec3(0.02f, 0.16f, 0.05f), kSteelDark);
                    box(k.close.at(at).of(NySkin::Stone), Vec3(kX + x, kTieTop + 0.07f, z), Vec3(0.06f, 0.06f, 0.06f), kCream);
                }
            }
        }
    // ---- footwalks outside the tracks, between the stations -------------------
    for (float a = kZ0 + 0.3f; a < kZ1; a += 1.0f) {
        if (atPlatform(a, 0.0f)) continue;
        float b = a;
        while (b < kZ1 - 0.35f && b - a < 24.0f && !atPlatform(b, 0.0f)) b += 0.05f;
        if (b - a < 1.0f) continue;
        const Vec3 at(kX, 0, 0.5f * (a + b));
        for (float s : { -1.0f, 1.0f }) {
            bar(k.base.at(at).of(NySkin::Planks), Vec3(kX + 3.86f * s, kTieTop - 0.01f, a), Vec3(kX + 3.86f * s, kTieTop - 0.01f, b), X * 0.40f, Y * 0.03f, kPlank);
            for (float z = a + 0.6f; z < b; z += 2.4f) {
                strap(k.fine.at(at).of(NySkin::Metal), Vec3(kX + 2.95f * s, 8.1f, z), Vec3(kX + 4.28f * s, kTieTop - 0.08f, z), Y * 0.04f, kSteelDark);
                strap(k.fine.at(at).of(NySkin::Metal), Vec3(kX + 2.95f * s, 8.77f, z), Vec3(kX + 4.28f * s, 8.77f, z), Y * 0.04f, kSteelDark);
            }
            const Vec3 p(kX + 4.28f * s, kTieTop, a), q(kX + 4.28f * s, kTieTop, b);
            SimpleMeshData& m = k.fine.at(at).of(NySkin::Metal);
            for (float y : { 1.05f, 0.55f }) bar(m, p + Y * y, q + Y * y, X * 0.022f, Y * 0.022f, kSteel);
            const int n = std::max(1, (int)std::lround((b - a) / 2.4f));
            for (int i = 0; i <= n; ++i) {
                const Vec3 u = lerp(p, q, (float)i / (float)n);
                bar(m, u - Y * 0.1f, u + Y * 1.05f, X * 0.025f, Z * 0.025f, kSteel);
            }
            railingSolid(k, p, q, 1.05f);
        }
        a = b - 1.0f + 1e-3f;
    }
    // Something to stand on, for whoever gets up here.
    for (float a = kZ0; a < kZ1 - 0.1f; a += 60.0f) {
        const float b = std::min(a + 60.0f, kZ1);
        k.out.solid(Vec3(kX, kTieTop - 0.12f, 0.5f * (a + b)), Vec3(4.3f, 0.12f, 0.5f * (b - a)), Surface::Wood);
    }
    // ---- the double crossovers -----------------------------------------------
    for (const auto& c : kCrossover) {
        const int n = 22;
        for (float way : { -1.0f, 1.0f })
            for (float g : { -0.75f, 0.75f })
                for (int i = 0; i < n; ++i) {
                    const float a = lerpf(c[0], c[1], (float)i / (float)n), b = lerpf(c[0], c[1], (float)(i + 1) / (float)n);
                    // A centimetre low, so that where the rails cross one of them wins.
                    rail(k, Vec3(kX + way * swing(a, c[0], c[1]) + g, kRailY - 0.012f, a), Vec3(kX + way * swing(b, c[0], c[1]) + g, kRailY - 0.012f, b));
                }
        for (float end : { c[0] + 2.0f, c[1] - 2.0f })
            for (float s : { -1.0f, 1.0f }) {
                // A switch machine beside each pair of points and the rods to them.
                const Vec3 p(kX + 3.62f * s, kTieTop + 0.14f, end);
                SimpleMeshData& m = k.close.at(p).of(NySkin::Metal);
                box(m, p, Vec3(0.2f, 0.12f, 0.45f), Vec3(.20f, .20f, .19f));
                rod(m, p + Y * 0.12f, p + Y * 0.2f, 0.12f, 0.10f, Vec3(.35f, .30f, .08f), 8);
                for (float d : { -0.25f, 0.25f }) bar(m, p + Vec3(0, -0.06f, d), Vec3(kX + 1.3f * s, p.y - 0.06f, end + d), Z * 0.02f, Y * 0.02f, kRailHead);
            }
        // The frogs in the middle, where the two paths cross: guard rails.
        const float m = 0.5f * (c[0] + c[1]);
        for (float s : { -1.0f, 1.0f })
            bar(k.close.at(Vec3(kX, 0, m)).of(NySkin::Metal), Vec3(kX + 0.45f * s, kRailY - 0.035f, m - 2.5f), Vec3(kX + 0.45f * s, kRailY - 0.035f, m + 2.5f), X * 0.03f, Y * 0.04f, kRust * 1.5f);
    }
    // ---- buffer stops ---------------------------------------------------------
    for (float t : { -kTrack, kTrack })
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 p(kX + t, kRailY, s < 0 ? kZ0 + 3.6f : kZ1 - 3.4f);
            NyPart& f = k.fine.at(p);
            box(f.of(NySkin::Wood), p + Vec3(0, 0.95f, -0.12f * s), Vec3(1.15f, 0.2f, 0.14f), Vec3(.45f, .08f, .05f));
            for (float g : { -0.75f, 0.75f }) {
                bar(f.of(NySkin::Metal), p + Vec3(g, 0, 0), p + Vec3(g, 1.3f, 0), X * 0.06f, Z * 0.06f, kSteelDark);
                bar(f.of(NySkin::Metal), p + Vec3(g, 1.2f, 0), p + Vec3(g, 0, 1.7f * s), X * 0.05f, Y * 0.06f, kSteelDark);
                box(f.of(NySkin::Metal), p + Vec3(g, 0.95f, -0.30f * s), Vec3(0.11f, 0.11f, 0.06f), kRailHead);
            }
            rod(f.of(NySkin::Metal), p + Vec3(0, 1.15f, 0), p + Vec3(0, 1.5f, 0), 0.05f, 0.05f, kSteelDark, 6);
            box(f.glow, p + Vec3(0, 1.55f, -0.06f * s), Vec3(0.09f, 0.09f, 0.05f), Vec3(1.0f, .08f, .05f));
            k.out.solid(p + Vec3(0, 0.6f, 0), Vec3(1.15f, 0.6f, 0.3f), Surface::Metal);
        }
    // ---- signals: a mast at the footwalk; the lights are the trains' business ---
    for (const Signal& s : signals()) {
        const Vec3 at = lens(s, 1) + Z * (0.16f * (float)s.way);
        NyPart& f = k.fine.at(at);
        SimpleMeshData& m = f.of(NySkin::Metal);
        rod(m, Vec3(at.x, 8.1f, at.z), Vec3(at.x, at.y + 0.5f, at.z), 0.05f, 0.05f, kSteelDark, 8);
        strap(m, Vec3(at.x, 8.2f, at.z), Vec3(kX + 2.95f * (float)s.way, 8.0f, at.z), Y * 0.05f, kSteelDark);
        box(m, at - Z * (0.06f * (float)s.way), Vec3(0.15f, 0.44f, 0.09f), Vec3(.03f, .03f, .03f));
        for (int i = 0; i < 3; ++i) {      // a hood over each lens, and the dark lens itself
            const Vec3 l = lens(s, i);
            const Vec3 out = Z * (float)-s.way;
            strap(m, l + Vec3(-0.09f, 0.03f, 0) , l + Vec3(-0.09f, 0.03f, 0) + out * 0.16f, Y * 0.05f, kSteelDark);
            strap(m, l + Vec3(0.09f, 0.03f, 0), l + Vec3(0.09f, 0.03f, 0) + out * 0.16f, Y * 0.05f, kSteelDark);
            strap(m, l + Vec3(0, 0.09f, 0), l + Vec3(0, 0.09f, 0) + out * 0.18f, X * 0.09f, kSteelDark);
        }
        box(m, at - Y * 0.75f + Z * (-0.03f * (float)s.way), Vec3(0.13f, 0.09f, 0.02f), kWhite);
    }
}

}} // namespace pm::nyel

namespace pm {
void buildNyElevated(const NewYork& city, const RoadNet&, NyDetail& out) {
    using namespace nyel;
    const Plan plan = makePlan(city);
    Kit k(out);
    layViaduct(plan, k);
    layTrack(plan, k);
    for (const StationPlan& s : plan.stations) layStation(s, plan, k);
    k.finish();
    static char name[kStations][32];
    for (int i = 0; i < kStations; ++i) {
        ny::streetName(kStation[i].street, name[i], sizeof name[i]);
        out.labels.push_back({ name[i], Vec3(kX, 0, kStation[i].z), 2 });
    }
}
}
