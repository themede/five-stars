// tilecheck.cpp - see tilecheck.h.
#include "tilecheck.h"
#include <complex>

namespace {

float toLinear(float s) { return s <= .04045f ? s / 12.92f : std::pow((s + .055f) / 1.055f, 2.4f); }
float toSrgb(float l) { return l <= .0031308f ? l * 12.92f : 1.055f * std::pow(l, 1 / 2.4f) - .055f; }
const float* linearTable() {
    static float t[256];
    static const bool made = [] { for (int i = 0; i < 256; ++i) t[i] = toLinear(i / 255.f); return true; }();
    (void)made;
    return t;
}
float luminance(const Vec3& c) { return .2126f * c.x + .7152f * c.y + .0722f * c.z; }

// CIE Lab: equal steps look about equally strong, 1 is just visible side by side.
Vec3 lab(const Vec3& c) {
    auto f = [](float t) { return t > .008856f ? std::cbrt(t) : 7.787f * t + 16 / 116.f; };
    const float x = f((.4124f * c.x + .3576f * c.y + .1805f * c.z) / .9505f);
    const float y = f(luminance(c));
    const float z = f((.0193f * c.x + .1192f * c.y + .9505f * c.z) / 1.089f);
    return Vec3(116 * y - 16, 500 * (x - y), 200 * (y - z));
}

// Threads are started for every call: a small picture is done before they are up.
void rows(int n, const std::function<void(int)>& f) { if (n <= 256) for (int i = 0; i < n; ++i) f(i); else forge::parallelFor(n, f); }

// A square periodic picture of vectors; halving averages 2x2.
struct Plane {
    int n = 0;
    std::vector<Vec3> v;
    explicit Plane(int N = 0) : n(N), v((size_t)N * N) {}
    const Vec3& at(int x, int y) const { return v[(size_t)(y & (n - 1)) * n + (x & (n - 1))]; }
    Vec3& at(int x, int y) { return v[(size_t)(y & (n - 1)) * n + (x & (n - 1))]; }
};
Plane halved(const Plane& p) {
    Plane o(p.n / 2);
    rows(o.n, [&](int y) {
        for (int x = 0; x < o.n; ++x) o.at(x, y) = (p.at(2*x, 2*y) + p.at(2*x+1, 2*y) + p.at(2*x, 2*y+1) + p.at(2*x+1, 2*y+1)) * .25f;
    });
    return o;
}
// The same picture on N x N cells, each the exact mean of what it covers.
Plane resampled(const Plane& p, int N) {
    std::vector<std::vector<std::pair<int, float>>> take(N);
    for (int i = 0; i < N; ++i) {
        const double a = (double)i * p.n / N, b = (double)(i + 1) * p.n / N;
        for (int k = (int)a; k < b && k < p.n; ++k) take[i].push_back({ k, (float)((std::min(b, k + 1.) - std::max(a, (double)k)) / (b - a)) });
    }
    Plane o(N);
    rows(N, [&](int y) {
        for (int x = 0; x < N; ++x) {
            Vec3 s(0,0,0);
            for (auto& ky : take[y]) for (auto& kx : take[x]) s = s + p.v[(size_t)ky.first * p.n + kx.first] * (ky.second * kx.second);
            o.v[(size_t)y * N + x] = s;
        }
    });
    return o;
}
Plane inLab(Plane p) { rows(p.n, [&](int y) { for (size_t i = (size_t)y * p.n, e = i + p.n; i < e; ++i) p.v[i] = lab(p.v[i]); }); return p; }
Vec3 meanOf(const Plane& p) { Vec3 s(0,0,0); for (const Vec3& c : p.v) s = s + c; return s * (1.f / p.v.size()); }
float spread(const Plane& p) {      // rms distance from the mean
    const Vec3 m = meanOf(p);
    double s = 0;
    for (const Vec3& c : p.v) s += dot(c - m, c - m);
    return (float)std::sqrt(s / p.v.size());
}
float bandBetween(const Plane& fine, const Plane& coarse) {    // rms of what halving takes away
    std::vector<double> row(fine.n);
    rows(fine.n, [&](int y) { double r = 0; for (int x = 0; x < fine.n; ++x) { const Vec3 d = fine.at(x, y) - coarse.at(x / 2, y / 2); r += dot(d, d); } row[y] = r; });
    double s = 0;
    for (double r : row) s += r;
    return (float)std::sqrt(s / fine.v.size());
}
float quantile(std::vector<float>& v, double f) {
    if (v.empty()) return 0;
    const size_t k = std::min(v.size() - 1, (size_t)(f * (v.size() - 1) + .5));
    std::nth_element(v.begin(), v.begin() + k, v.end());
    return v[k];
}

Plane colourPlane(const Image& c) {
    const float* L = linearTable();
    Plane p(c.w);
    rows(c.h, [&](int y) { for (int x = 0; x < c.w; ++x) { const uint8_t* q = c.at(x, y); p.at(x, y) = Vec3(L[q[0]], L[q[1]], L[q[2]]); } });
    return p;
}
const Vec3 kPreviewLight(-.65f, -.55f, .62f);
Vec3 normalAt(const Image& m, int x, int y) { const uint8_t* n = m.at(x, y); return Vec3(n[0], n[1], n[2]) * (2.f / 255) - Vec3(1, 1, 1); }
// What the eye gets: colour, shaded by relief and occlusion, linear light.
Plane litPlane(const TileMaps& m) {
    const Vec3 light = normalize(kPreviewLight);
    Plane p = colourPlane(m.color);
    rows(p.n, [&](int y) { for (int x = 0; x < p.n; ++x)
        p.at(x, y) = p.at(x, y) * ((.32f + 1.15f * std::max(0.f, dot(normalAt(m.normal, x, y), light))) * m.occlusion.at(x, y)[0] / 255.f); });
    return p;
}

// ------------------------------------------------------------------ seam ---
// For every line between two columns (then rows) the jump across it, averaged
// over runs of 1/64 of the tile and divided by how lively the texture is right
// beside it. The wrap is one of those lines. It must not stand out: FAIL when
// it is well above the liveliest one line in a hundred and nothing inside looks
// like it (the edges of joints and frames do).
//
// The slope across the line is different: central differences spread a step of
// the height over the two texels beside it, equal on both, so there it is a
// stripe that is looked for. Slopes that only change sign at the edge are a
// valley or a ridge, two frames that meet, and no fault.
struct SeamResult { float ratio = 0, jump = 0; std::string where; bool alone = false; };
SeamResult seamOf(const Image& im, int channel, const char* label, int stripeAxis = -1) {
    SeamResult worst;
    const int n = im.w, seg = std::max(8, n / 64), segs = n / seg, reach = 6;
    for (int axis = 0; axis < 2; ++axis) {
        const bool stripe = axis == stripeAxis;
        std::vector<float> mean((size_t)n * segs);      // of every run of every line
        rows(n, [&](int x) {
            for (int s = 0; s < segs; ++s) {
                int sum = 0;
                for (int k = s * seg; k < (s + 1) * seg; ++k) sum += axis ? im.at(k, x)[channel] : im.at(x, k)[channel];
                mean[(size_t)x * segs + s] = sum / (float)seg;
            }
        });
        std::vector<float> score(n), jump(n);
        for (int x = 0; x < n; ++x) {
            double s2 = 0, j2 = 0;
            for (int s = 0; s < segs; ++s) {
                auto line = [&](int k) { return mean[(size_t)((x + k + n) % n) * segs + s]; };     // -1 and 0 are the two beside the wrap
                auto step = [&](int k) { return line(k) - line(k - 1); };
                float around = 0;
                for (int k = 2; k <= reach; ++k) around += step(k) * step(k) + step(-k) * step(-k);
                const float j = stripe ? .5f * (line(-1) + line(0)) - .25f * (line(-3) + line(-2) + line(1) + line(2))
                                       : step(0) - .5f * (step(1) + step(-1));
                const float r = std::min(20.f, std::fabs(j) / (std::sqrt(around / (2 * reach - 2)) + .5f));
                s2 += r * r;
                j2 += j * j;
            }
            score[x] = (float)std::sqrt(s2 / segs);
            jump[x] = (float)std::sqrt(j2 / segs);
        }
        std::vector<float> inside(score.begin() + reach + 1, score.end() - reach);
        const float ratio = score[0] / std::max(.2f, quantile(inside, .99));
        bool alone = true;                              // nowhere inside does a line jump about as hard
        for (int x = reach + 1; x < n - reach; ++x) if (score[x] >= .6f * score[0] && jump[x] >= .6f * jump[0]) alone = false;
        if (ratio > worst.ratio) worst = { ratio, jump[0], std::string(label) + (axis ? ", top/bottom edge" : ", left/right edge"), alone };
    }
    return worst;
}
void checkSeam(Report& r, const TileMaps& m, const TileCheckInfo& info, TileFindings& f) {
    Image grey(m.color.w, m.color.h, 1);
    for (size_t i = 0; i < grey.px.size(); ++i) grey.px[i] = (uint8_t)((54 * m.color.px[i*3] + 183 * m.color.px[i*3+1] + 19 * m.color.px[i*3+2]) >> 8);
    // A joint that runs along the edge is a strong line with doubles inside: it
    // counts as no more than they do. Under 0.8 of 255 nobody sees a line,
    // however even the texture is.
    auto weight = [](const SeamResult& s) { return s.alone && s.jump > .8f ? s.ratio : std::min(1.f, s.ratio); };
    SeamResult w;
    for (const SeamResult& s : { seamOf(grey, 0, "colour"), seamOf(m.normal, 0, "relief", 0), seamOf(m.normal, 1, "relief", 1), seamOf(m.roughness, 0, "roughness") })
        if (weight(s) > weight(w) || w.where.empty()) w = s;
    f.seam = weight(w);
    if (info.panel) { r.add("seam", kNA, "one picture on one object, its edges are frames"); return; }
    r.add("seam", f.seam > 1.6f ? kFail : f.seam > 1.2f ? kWarn : kOk, "%.2f of the liveliest lines inside (warn 1.2, FAIL 1.6), jump %.1f of 255 in %s%s", f.seam, w.jump, w.where.c_str(),
          w.ratio > 1.2f && !w.alone ? ", a joint like others inside" : "");
}

// ---------------------------------------------------------------- repeat ---
// Two things give a repeat away, both measured on the lit tile in Lab.
//
// Blotches: tone areas wider than 1/8 of the tile. From across the street they
// are all that is left, and they come back at every period. A lively fine
// pattern hides them a little, hence the division.
// What a tile repeats inside itself is its pattern, slabs in thirds or halves,
// and no blotch: of all such patterns the one that explains most is taken out.
//
// Lone spots: for every patch of about 1/10 of the tile, how far the most similar
// patch elsewhere in the tile is. A joint, a knit stitch, a grain of asphalt
// has a double; one crack among even grain has none, and the eye finds it again
// in every repeat. The number is how far the loneliest patches stand above the
// typical one. A lively texture hides them, but only partly: hence the root.
// Smaller patches count every rust dot that nobody notices and miss what does
// catch the eye, a loop in bark or a dark clump of leaves.
//
// Scaled so that 1 of either is where the eye begins to catch it in the 4x4
// sheets. Set on 24 December 2026 against 40 materials marked by eye before the
// numbers were known, then tried on the older maps of the game. The two add up
// like the sides of a right angle.
//
// Patches are looked for at whole cells. Three slabs to a tile do not fall on a
// grid of 64 and none would find its double, so the search runs on 64 and on 60
// (thirds, fifths, sixths) and the calmer answer counts: a grid that does not
// fit can only add loneliness.
//
// A strip (a trench along the street) is laid once across: what is the same
// all along it is taken out first, what comes back along the street stays.
const float kBlotchSeen = .85f, kLoneSeen = .70f;
float loneliness(float patch, float typical) { return (patch - typical) / std::sqrt(typical + .5f) / kLoneSeen; }
// Rms of the tone areas of 1/8, less the pattern of ku x kv repeats that explains
// them best. `fine` has 24 cells: halves, thirds and quarters fall on it. The mean
// over the repeats also takes a share 1/(ku kv) of what is random; that is put back.
float blotchiness(const Plane& fine) {
    const int n = fine.n;
    const Vec3 mean = meanOf(fine);
    float least = 1e9f;
    for (int ku = 1; ku <= 4; ++ku) for (int kv = 1; kv <= 4; ++kv) {
        if ((ku == 1) != (kv == 1)) continue;       // a stripe down the whole tile is no pattern: it comes back across
        std::vector<Vec3> area(64, Vec3(0,0,0));
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
            Vec3 s(0,0,0);
            for (int j = 0; j < kv; ++j) for (int i = 0; i < ku; ++i) s = s + fine.v[(size_t)((y + j * n / kv) % n) * n + (x + i * n / ku) % n];
            const Vec3 pattern = ku * kv == 1 ? mean : s * (1.f / (ku * kv));
            area[(size_t)(y * 8 / n) * 8 + x * 8 / n] = area[(size_t)(y * 8 / n) * 8 + x * 8 / n] + (fine.v[(size_t)y * n + x] - pattern) * (64.f / (n * n));
        }
        double s2 = 0;
        for (const Vec3& a : area) s2 += dot(a, a);
        least = std::min(least, (float)std::sqrt(s2 / 64 / (ku * kv == 1 ? 1. : 1 - 1. / (ku * kv))));
    }
    return least;
}
Plane withoutRows(Plane p) {
    for (int y = 0; y < p.n; ++y) {
        Vec3 s(0,0,0), *row = &p.v[(size_t)y * p.n];
        for (int x = 0; x < p.n; ++x) s = s + row[x];
        s = s * (1.f / p.n);
        for (int x = 0; x < p.n; ++x) row[x] = row[x] - s;
    }
    return p;
}
float loneSpots(const Plane& p, std::vector<TileFindings::Spot>& spots) {
    const int B = 6, step = 2, n = p.n, side = (n + step - 1) / step, wide = 2 * n;
    std::vector<Vec3> twice((size_t)wide * (n + B));            // no wrapping in the inner loop
    for (int y = 0; y < n + B; ++y) for (int x = 0; x < wide; ++x) twice[(size_t)y * wide + x] = p.v[(size_t)(y % n) * n + x % n];
    auto at = [&](int x, int y) -> const Vec3& { return twice[(size_t)y * wide + x]; };
    std::vector<float> lonely((size_t)side * side);
    forge::parallelFor(side * side, [&](int i) {
        const int px = i % side * step, py = i / side * step;
        float best = 1e9f;
        for (int ty = 0; ty < n; ++ty) for (int tx = 0; tx < n; ++tx) {
            if (std::min(tx, n - tx) < B && std::min(ty, n - ty) < B) continue;     // itself
            const int qx = (px + tx) % n, qy = (py + ty) % n;
            float e = 0;
            for (int j = 0; j < B && e < best; ++j) for (int k = 0; k < B; ++k) { const Vec3 d = at(px + k, py + j) - at(qx + k, qy + j); e += dot(d, d); }
            best = std::min(best, e);
        }
        lonely[i] = std::sqrt(best / (B * B));
    });
    std::vector<float> sorted = lonely;
    const float typical = quantile(sorted, .5), top = quantile(sorted, .998);
    // The spots themselves, strongest first, two patches apart at least.
    std::vector<int> order((size_t)side * side);
    for (size_t i = 0; i < order.size(); ++i) order[i] = (int)i;
    std::sort(order.begin(), order.end(), [&](int a, int b) { return lonely[a] > lonely[b]; });
    spots.clear();
    for (int i : order) {
        const float strength = loneliness(lonely[i], typical);
        if (strength < .75f || spots.size() >= 8) break;
        const float u = std::fmod((i % side * step + B * .5f) / n, 1.f), v = std::fmod((i / side * step + B * .5f) / n, 1.f);
        bool close = false;
        for (const TileFindings::Spot& s : spots) {
            const float du = std::fabs(s.u - u), dv = std::fabs(s.v - v);
            close |= std::max(std::min(du, 1 - du), std::min(dv, 1 - dv)) < 2.f * B / n;
        }
        if (!close) spots.push_back({ u, v, (float)B / n, strength });
    }
    return loneliness(top, typical);
}
void checkRepeat(Report& r, std::vector<Plane> pyramid, Plane fifths, Plane areas, const TileCheckInfo& info, TileFindings& f) {
    if (info.strip) { for (Plane& p : pyramid) p = withoutRows(p); fifths = withoutRows(fifths); areas = withoutRows(areas); }
    // pyramid: 128, 64, 32, 16, 8 in Lab
    const float b1 = bandBetween(pyramid[0], pyramid[1]), b2 = bandBetween(pyramid[1], pyramid[2]), b3 = bandBetween(pyramid[2], pyramid[3]);
    const float fine = std::sqrt(b1*b1 + b2*b2 + b3*b3), coarse = blotchiness(areas);
    f.blotches = coarse / (1 + .08f * fine) / kBlotchSeen;

    std::vector<TileFindings::Spot> other;
    f.lone = loneSpots(pyramid[1], f.spots);
    const float onFifths = loneSpots(fifths, other);
    if (onFifths < f.lone) { f.lone = onFifths; f.spots = other; }
    const float lone = std::min(2.5f, f.lone);      // a dozen rust dots are not ten times worse than one crack
    f.repeat = std::sqrt(f.blotches * f.blotches + lone * lone);

    // The blotches as a picture, spread to the full range around grey.
    const Plane& q = pyramid[3];
    f.blur = Image(256, 256, 1);
    const Vec3 m = meanOf(q);
    for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) {
        const float sx = (x + .5f) / 256 * q.n - .5f, sy = (y + .5f) / 256 * q.n - .5f;
        const int ix = (int)std::floor(sx), iy = (int)std::floor(sy);
        const float fx = sx - ix, fy = sy - iy;
        const float L = lerp(lerp(q.at(ix, iy).x, q.at(ix+1, iy).x, fx), lerp(q.at(ix, iy+1).x, q.at(ix+1, iy+1).x, fx), fy) - m.x;
        f.blur.at(x, y)[0] = (uint8_t)clampf(128 + L * 16, 0, 255);
    }

    if (info.panel) { r.add("repeat", kNA, "one picture on one object"); return; }
    char where[96] = "";
    if (!f.spots.empty() && f.lone > .6f) snprintf(where, sizeof where, "; loneliest spot at %.2f,%.2f", f.spots[0].u, f.spots[0].v);
    r.add("repeat", f.repeat >= 1.85f ? kFail : f.repeat >= 1.15f ? kWarn : kOk, "%.2f (warn 1.15, FAIL 1.85): blotches %.2f, lone spots %.2f%s%s", f.repeat, f.blotches, f.lone, where, info.strip ? "; judged along the strip only" : "");
}

// ---------------------------------------------------------------- albedo ---
// Coal reflects 2 %, fresh snow 85 %. The game lights with real ratios, so a
// colour outside is a hole or a lamp. The same limits as `colour` in check.cpp.
void checkAlbedo(Report& r, const TileMaps& m, const Plane& colour) {
    std::vector<float> Y;
    Y.reserve(colour.v.size());
    for (size_t i = 0; i < colour.v.size(); ++i) if (m.metallic.px.empty() || m.metallic.px[i] < 128) Y.push_back(luminance(colour.v[i]));
    if (Y.empty()) { r.add("albedo", kNA, "all metal"); return; }
    size_t dark = 0, bright = 0;
    for (size_t i = 0; i < Y.size(); ++i) { dark += Y[i] < .02f; bright += Y[i] > .85f; }
    const double d = 100.0 * dark / Y.size(), b = 100.0 * bright / Y.size();
    const float lo = quantile(Y, .01), mid = quantile(Y, .5), hi = quantile(Y, .99);
    r.add("albedo", d > 40 || b > 20 ? kFail : d > 5 || b > 1 ? kWarn : kOk, "linear %.3f .. %.3f .. %.3f; under 0.02: %.1f%%, over 0.85: %.1f%%", lo, mid, hi, d, b);
}

// ----------------------------------------------------------------- metal ---
// The colour of a metal is its reflectance, 0.3 and up when clean. A texel is
// metal or it is not: paint, rust and dirt on it are not, and what lies between
// belongs to thin edges only.
void checkMetal(Report& r, const TileMaps& m, const Plane& colour) {
    if (m.metallic.px.empty()) { r.add("metal", kNA, "none"); return; }
    size_t metal = 0, half = 0, dark = 0;
    for (size_t i = 0; i < m.metallic.px.size(); ++i) {
        const int v = m.metallic.px[i];
        half += v > 51 && v < 204;
        if (v >= 128) { ++metal; dark += luminance(colour.v[i]) < .15f; }
    }
    const double all = (double)m.metallic.px.size(), h = 100 * half / all, d = metal ? 100.0 * dark / metal : 0;
    const bool dirty = d > 30 && dark > .02 * all;      // a few rivets do not matter
    r.add("metal", h > 15 || dirty ? kWarn : kOk, "%.1f%% metal, %.0f%% of it darker than metals get; neither one nor the other: %.1f%%%s%s", 100 * metal / all, d, h,
          h > 15 ? "; decide where it is bare" : "", dirty ? "; the dark is dirt or rust, not metal" : "");
}

// ----------------------------------------------------------------- rough ---
void checkRough(Report& r, const TileMaps& m, const TileCheckInfo& info) {
    std::vector<float> v(m.roughness.px.size());
    size_t mirror = 0;
    double sum = 0;
    for (size_t i = 0; i < v.size(); ++i) { v[i] = m.roughness.px[i] / 255.f; sum += v[i]; mirror += v[i] < .06f; }
    const float lo = quantile(v, .01), hi = quantile(v, .99);
    const double shiny = 100.0 * mirror / v.size();
    // Below 0.06 the highlight of the sun is smaller than a pixel and flickers.
    // A spread under 0.03 could be one number instead of a map.
    const char* why = shiny > 1 && !info.panel ? "; mirror-like texels flicker" : hi - lo < .03f ? "; one number would do" : "";
    r.add("rough", hi < .06f ? kFail : *why ? kWarn : kOk, "%.2f .. %.2f, mean %.2f; under 0.06: %.1f%%%s", lo, hi, sum / v.size(), shiny, why);
}

// ------------------------------------------------------------------ maps ---
void checkMaps(Report& r, const TileMaps& m) {
    auto stuck = [](const Image& im, int value) { size_t n = 0; for (size_t i = 0; i < im.px.size(); i += im.ch) { bool any = false; for (int c = 0; c < im.ch; ++c) any |= im.px[i + c] == value; n += any; } return 100.0 * n / (im.px.size() / im.ch); };
    auto deviation = [](const Image& im) { double s = 0, s2 = 0; for (uint8_t p : im.px) { s += p; s2 += (double)p * p; } const double n = (double)im.px.size(); return std::sqrt(std::max(0.0, s2 / n - s * s / n / n)); };
    const double c0 = stuck(m.color, 0), c1 = stuck(m.color, 255), r0 = stuck(m.roughness, 0), r1 = stuck(m.roughness, 255), a0 = stuck(m.occlusion, 0);
    // Roughness at its full 1 is chalk and rarely matters; the rest is lost shape.
    const double worst = std::max(std::max(c0, c1), std::max(std::max(r0, r1 / 8), a0));
    // Half a step of deviation is only the bake rounding up and down.
    // A map without any change is a map somebody forgot. Occlusion may be all white on a flat thing.
    std::string flat;
    double grey = 0;
    for (int c = 0; c < 3; ++c) { double s = 0, s2 = 0; for (size_t i = c; i < m.color.px.size(); i += 3) { s += m.color.px[i]; s2 += (double)m.color.px[i] * m.color.px[i]; } const double n = m.color.px.size() / 3.0; grey = std::max(grey, std::sqrt(std::max(0.0, s2/n - s*s/n/n))); }
    if (grey < .7) flat += " colour";
    if (deviation(m.roughness) < .7) flat += " roughness";
    const int level = worst > 5 || flat == " colour roughness" ? kFail : worst > .5 || !flat.empty() ? kWarn : kOk;
    r.add("maps", level, "stuck at the end of the scale: colour %.1f%% black %.1f%% white, roughness %.1f%% / %.1f%%, occlusion %.1f%%%s%s", c0, c1, r0, r1, a0, flat.empty() ? "" : "; no variation in", flat.c_str());
}

// ---------------------------------------------------------------- relief ---
typedef std::complex<float> Cx;
void fft(Cx* a, int n, bool back) {
    for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (int len = 2; len <= n; len <<= 1) {
        const float ang = (back ? 2 : -2) * kPi / len;
        const Cx w(std::cos(ang), std::sin(ang));
        for (int i = 0; i < n; i += len) { Cx t(1); for (int k = 0; k < len / 2; ++k) { const Cx u = a[i+k], v = a[i+k+len/2] * t; a[i+k] = u + v; a[i+k+len/2] = u - v; t *= w; } }
    }
    if (back) for (int i = 0; i < n; ++i) a[i] /= (float)n;
}
void fft2(std::vector<Cx>& a, int n, bool back) {
    rows(n, [&](int y) { fft(&a[(size_t)y * n], n, back); });
    rows(n, [&](int x) { std::vector<Cx> c(n); for (int y = 0; y < n; ++y) c[y] = a[(size_t)y*n + x]; fft(c.data(), n, back); for (int y = 0; y < n; ++y) a[(size_t)y*n + x] = c[y]; });
}
// Slopes 1 = 45 degrees. x and y of the plane are -dh/dx and -dh/dy.
Plane slopes(const Image& normal) {
    Plane p(normal.w);
    rows(p.n, [&](int y) { for (int x = 0; x < p.n; ++x) { const Vec3 q = normalAt(normal, x, y); const float z = std::max(.06f, q.z); p.at(x, y) = Vec3(q.x / z, q.y / z, 0); } });
    return p;
}
void checkRelief(Report& r, const TileMaps& m, const Plane& full, const TileCheckInfo& info, TileFindings& f) {
    std::vector<float> s(full.v.size());
    double sum = 0;
    for (size_t i = 0; i < s.size(); ++i) { const Vec3& q = full.v[i]; const float t = q.x*q.x + q.y*q.y; sum += t; s[i] = std::sqrt(t); }
    const float typical = std::atan((float)std::sqrt(sum / s.size())) / DEG2RAD, steep = std::atan(quantile(s, .99)) / DEG2RAD;

    // The height whose slopes these are, by least squares in the frequency
    // domain, and the share of the slopes no height explains.
    const Plane& p = full;
    const int n = p.n;
    std::vector<Cx> X(p.v.size()), Y(p.v.size()), H(p.v.size());
    for (size_t i = 0; i < p.v.size(); ++i) { X[i] = p.v[i].x; Y[i] = p.v[i].y; }
    fft2(X, n, false); fft2(Y, n, false);
    std::vector<float> wave(n);
    for (int i = 0; i < n; ++i) wave[i] = (8 * std::sin(2 * kPi * i / n) - std::sin(4 * kPi * i / n)) / 6;
    double all = 0, left = 0;
    const float dx = info.metres / n;
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
        const size_t i = (size_t)y * n + x;
        // Slopes were taken over five texels, as bakeTile does.
        const Cx kx(0, -wave[x] / dx), ky(0, -wave[y] / dx);
        const float k2 = std::norm(kx) + std::norm(ky);
        if (k2 < 1e-6f / (dx * dx)) { H[i] = 0; continue; }
        H[i] = (std::conj(kx) * X[i] + std::conj(ky) * Y[i]) / k2;
        all += std::norm(X[i]) + std::norm(Y[i]);
        left += std::norm(X[i] - kx * H[i]) + std::norm(Y[i] - ky * H[i]);
    }
    fft2(H, n, true);
    const double odd = all > 0 ? 100 * left / all : 0;
    std::vector<float> h(H.size());
    for (size_t i = 0; i < h.size(); ++i) h[i] = H[i].real();
    std::vector<float> sorted = h;
    const float lo = quantile(sorted, .005), hi = quantile(sorted, .995);
    f.height = Image(std::min(n, 512), std::min(n, 512), 1);
    for (int y = 0; y < f.height.h; ++y) for (int x = 0; x < f.height.w; ++x) f.height.at(x, y)[0] = (uint8_t)(255 * saturate((h[(size_t)(y * n / f.height.h) * n + x * n / f.height.w] - lo) / std::max(1e-9f, hi - lo)) + .5f);
    // Hollows are the shaded places: height above its surroundings and
    // occlusion rise together, unless the relief is inside out.
    double sh = 0, sa = 0, shh = 0, saa = 0, sha = 0;
    const int R = std::max(2, n / 64), hop = std::max(2, n / 256);
    for (int y = 0; y < n; y += hop) for (int x = 0; x < n; x += hop) {
        auto at = [&](int i, int j) { return h[(size_t)((j + n) % n) * n + (i + n) % n]; };
        const double a = m.occlusion.at(x, y)[0], q = at(x, y) - .25f * (at(x+R, y) + at(x-R, y) + at(x, y+R) + at(x, y-R));
        sh += q; sa += a; shh += q*q; saa += a*a; sha += q*a;
    }
    const double c = (double)(n / hop) * (n / hop), vh = shh/c - sh*sh/c/c, va = saa/c - sa*sa/c/c;
    const double agree = vh > 0 && va > .25 ? (sha/c - sh*sa/c/c) / std::sqrt(vh * va) : 0;

    int level = kOk;
    std::string why;
    auto say = [&](int lv, const char* text) { level = std::max(level, lv); why += std::string("; ") + text; };
    // A flat texel is stored as 128, a third of a degree off the middle of the scale.
    if (typical < .36f) say(kWarn, "flat: the normal map is empty");
    else if (typical < .8f) say(kWarn, "too faint to catch the light");
    if (steep > 80) say(kFail, "cliffs: a normal map cannot hold them"); else if (steep > 65) say(kWarn, "very steep edges, lit as thin white and black lines");
    // Clipping and rounding leave 1 to 10 %; a flipped channel leaves half.
    if (typical >= .8f && odd > 35) say(kFail, "no surface has such slopes (a channel flipped, or maps of two materials)"); else if (typical >= .8f && odd > 20) say(kWarn, "partly not the slopes of a surface");
    if (agree < -.15) say(kFail, "inside out: the hollows are lit and the bumps shaded");
    r.add("relief", level, "slopes %.1f typical, %.0f steepest, %.2g mm deep; unexplained %.0f%%, agrees with occlusion %+.2f%s", typical, steep, (hi - lo) * 1000, odd, agree, why.c_str());
}

// ---------------------------------------------------------- detail, mips ---
// A pixel of a 1080p screen covers distance x 1.07 mm (60 degrees high).
const float kPixel = .00107f;
void checkDetail(Report& r, const TileMaps& m, const Plane& labFull, const Plane& slope, const TileCheckInfo& info) {
    const int n = m.color.w;
    const float texel = info.metres / n, sharp = texel / kPixel;
    // What the finest octave holds: colour in Lab, relief in degrees.
    const Plane labHalf = halved(labFull), slopeHalf = halved(slope);
    const float c = bandBetween(labFull, labHalf), s = std::atan(bandBetween(slope, slopeHalf)) / DEG2RAD;
    const bool empty = c < .5f && s < .35f;    // rounding alone makes 0.4
    // Things of the street are looked at from about two metres.
    const bool soft = info.metres > .2f && sharp > 3;
    r.add("detail", empty || soft ? kWarn : kOk, "texel %.2g mm, sharp from %.2g m on; finest octave holds %.1f colour, %.1f degrees%s", texel * 1000, sharp, c, s,
          empty ? "; half the size would look the same" : soft ? "; blurred at arm's length, raise the size" : "");
}
void checkMips(Report& r, const TileMaps& m, const Plane& colour, const Plane& labFull, const Plane& slope, const TileCheckInfo& info) {
    const bool small = info.metres < .2f;
    const float dist = small ? 3.f : 15.f, pixel = dist * kPixel;
    Plane c = colour, s = slope;
    const float near = spread(labFull);
    double before = 0, after = 0;
    for (const Vec3& q : s.v) before += dot(q, q);
    before /= s.v.size();
    while (c.n > 8 && info.metres / c.n < pixel * .75f) { c = halved(c); s = halved(s); }
    for (const Vec3& q : s.v) after += dot(q, q);
    after /= s.v.size();
    const float far = spread(inLab(c));
    double rough = 0;
    for (uint8_t p : m.roughness.px) rough += p;
    rough /= 255.0 * m.roughness.px.size();
    const float lost = (float)std::max(0.0, before - after), want = widen((float)rough, lost), gap = want - (float)rough;
    // Averaged normals point straight up, so a rough wall turns glossy with
    // distance unless its roughness already carries the lost slopes. Glass is meant to shine.
    const bool flat = !small && far < .6f, glossy = gap > .12f && !info.panel;
    r.add("mips", flat || glossy ? kWarn : kOk, "colour contrast %.1f near, %.1f from %.0f m; roughness there should be %.2f, the map gives %.2f%s%s", near, far, dist, want, rough,
          flat ? "; one flat colour from there" : "", glossy ? "; will shine from afar" : "");
}

// ----------------------------------------------------------- drift, time ---
void checkDrift(Report& r, const TileMaps& m, const TileMaps* game) {
    if (!game || !game->color.w) { r.add("drift", kNA, "the game has no such tile yet"); return; }
    auto mean = [](const Image& c) { const Vec3 s = meanColour(c) * (1 / 255.f); return Vec3(toLinear(s.x), toLinear(s.y), toLinear(s.z)); };
    const Vec3 a = mean(game->color), b = mean(m.color);
    const float d = length(lab(a) - lab(b));
    // The game tints most tiles by dividing by this mean: objects painted for
    // the old one shift by as much.
    r.add("drift", d > 8 ? kFail : d > 3 ? kWarn : kOk, "mean colour %.1f from the game's (3 is noticed side by side), %.0f%% as bright", d, 100 * luminance(b) / std::max(1e-4f, luminance(a)));
}
void checkTime(Report& r, const TileCheckInfo& info) {
    if (info.wall < 0) { r.add("time", kNA, "not baked now"); return; }
    // Other work on the machine stretches the clock, not the processor time.
    const double alone = info.cpu >= 0 ? std::min(info.wall, info.cpu / forge::threadCount() * 1.25) : info.wall;
    r.add("time", alone > 3 ? kFail : alone > 2 ? kWarn : kOk, "%.2f s by the clock, about %.2f s on a free machine (limit 3)", info.wall, alone);
}

} // namespace

Vec3 meanColour(const Image& c) {
    const float* L = linearTable();
    double s[3] = {};
    for (size_t i = 0; i + 2 < c.px.size(); i += 3) for (int k = 0; k < 3; ++k) s[k] += L[c.px[i + k]];
    const double n = std::max<size_t>(1, c.px.size() / 3);
    return Vec3(toSrgb((float)(s[0] / n)), toSrgb((float)(s[1] / n)), toSrgb((float)(s[2] / n))) * 255.f;
}

Image litFromMaps(const TileMaps& m) {
    Image out(m.color.w, m.color.h);
    const Vec3 light = normalize(kPreviewLight);
    rows(out.h, [&](int y) {
        for (int x = 0; x < out.w; ++x) {
            const uint8_t* c = m.color.at(x, y);
            const float k = std::sqrt((.32f + 1.15f * std::max(0.f, dot(normalAt(m.normal, x, y), light))) * m.occlusion.at(x, y)[0] / 255.f);
            for (int i = 0; i < 3; ++i) out.at(x, y)[i] = (uint8_t)std::min(255.f, c[i] * k + .5f);
        }
    });
    return out;
}

void checkTile(Report& r, const TileMaps& m, const TileCheckInfo& info, TileFindings* found) {
    TileFindings local, &f = found ? *found : local;
    const int n = m.color.w;
    const size_t px = (size_t)n * n;
    if (!tileSizeValid(n) || m.color.px.size() != px * 3 || m.normal.px.size() != px * 3 || m.roughness.px.size() != px || m.occlusion.px.size() != px || (!m.metallic.px.empty() && m.metallic.px.size() != px)) {
        r.add("maps", kFail, "a map is missing or of another size");
        return;
    }
    Plane lit = litPlane(m);
    if (lit.n < 128) { Plane up(128); for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) up.at(x, y) = lit.at(x * lit.n / 128, y * lit.n / 128); lit = up; }
    while (lit.n > 512) lit = halved(lit);
    const Plane fifths = inLab(resampled(lit, 60)), areas = inLab(resampled(lit, 24));
    while (lit.n > 128) lit = halved(lit);
    std::vector<Plane> pyramid;
    for (; lit.n >= 8; lit = halved(lit)) pyramid.push_back(inLab(lit));
    const Plane colour = colourPlane(m.color), labFull = inLab(colour), slope = slopes(m.normal);
    checkSeam(r, m, info, f);
    checkRepeat(r, pyramid, fifths, areas, info, f);
    checkAlbedo(r, m, colour);
    checkMetal(r, m, colour);
    checkRough(r, m, info);
    checkMaps(r, m);
    checkRelief(r, m, slope, info, f);
    checkDetail(r, m, labFull, slope, info);
    checkMips(r, m, colour, labFull, slope, info);
    checkDrift(r, m, info.game);
    checkTime(r, info);
}
