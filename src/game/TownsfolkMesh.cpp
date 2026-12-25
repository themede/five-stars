#include "TownsfolkMesh.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
namespace tfolk {

// ---- weights ---------------------------------------------------------------------------
TfHold& TfHold::add(int b, float weight) {
    if (weight <= 1e-4f) return *this;
    for (int i = 0; i < 4; ++i) if (w[i] > 0.0f && bone[i] == b) { w[i] += weight; return *this; }
    int least = 0;
    for (int i = 1; i < 4; ++i) if (w[i] < w[least]) least = i;
    if (weight > w[least]) { bone[least] = b; w[least] = weight; }
    return *this;
}

TfHold& TfHold::even() {
    const float all = w[0] + w[1] + w[2] + w[3];
    if (all > 1e-6f) for (float& x : w) x /= all;
    else *this = on(bone[0]);
    return *this;
}

TfHold mixHold(const TfHold& a, const TfHold& b, float t) {
    TfHold h;
    for (int i = 0; i < 4; ++i) h.add(a.bone[i], a.w[i] * (1.0f - t));
    for (int i = 0; i < 4; ++i) h.add(b.bone[i], b.w[i] * t);
    return h.even();
}

// ---- curves ----------------------------------------------------------------------------
TfCurve::TfCurve(std::initializer_list<std::pair<float, float>> points) : m_p(points) {
    const size_t n = m_p.size();
    m_slope.assign(n, 0.0f);
    if (n < 2) return;
    std::vector<float> d(n - 1);
    for (size_t i = 0; i + 1 < n; ++i) d[i] = (m_p[i + 1].second - m_p[i].second) / std::max(m_p[i + 1].first - m_p[i].first, 1e-6f);
    m_slope[0] = d[0]; m_slope[n - 1] = d[n - 2];
    // The harmonic mean of the two sides, and level at every top and bottom.
    for (size_t i = 1; i + 1 < n; ++i) m_slope[i] = d[i - 1] * d[i] <= 0.0f ? 0.0f : 2.0f * d[i - 1] * d[i] / (d[i - 1] + d[i]);
}

float TfCurve::operator()(float x) const {
    if (m_p.empty()) return 0.0f;
    if (x <= m_p.front().first) return m_p.front().second;
    if (x >= m_p.back().first) return m_p.back().second;
    size_t i = 0;
    while (m_p[i + 1].first < x) ++i;
    const float w = m_p[i + 1].first - m_p[i].first, t = (x - m_p[i].first) / w, t2 = t * t, t3 = t2 * t;
    return m_p[i].second * (2 * t3 - 3 * t2 + 1) + m_p[i + 1].second * (3 * t2 - 2 * t3) + w * (m_slope[i] * (t3 - 2 * t2 + t) + m_slope[i + 1] * (t3 - t2));
}

// ---- shapes and sheets -------------------------------------------------------------------
Vec3 TfShape::normal(float u, float v) const {
    constexpr float e = 0.004f;
    const Vec3 du = pos(u + e, v) - pos(u - e, v), dv = pos(u, v + e) - pos(u, v - e), n = cross(du, dv);
    if (length(n) > 1e-10f) return normalize(n);
    return normalizeSafe(dv, Vec3(0, 1, 0));                     // a pole: straight on
}

void TfSheet::size(int rows_, int cols_, bool wrap_) {
    rows = rows_; cols = cols_; wrap = wrap_;
    const size_t n = (size_t)(rows * cols);
    p.assign(n, Vec3()); h.assign(n, TfHold::on(0)); ao.assign(n, 1.0f); tone.assign(n, Vec3(1, 1, 1)); crease.assign((size_t)rows, 0);
}

std::vector<float> spread(float a, float b, int n) {
    std::vector<float> v((size_t)std::max(n, 2));
    for (size_t i = 0; i < v.size(); ++i) v[i] = lerpf(a, b, (float)i / (float)(v.size() - 1));
    return v;
}

std::vector<float> spread(float a, float b, int n, std::initializer_list<float> must) {
    std::vector<float> v = spread(a, b, n);
    const float step = std::fabs(b - a) / (float)std::max(n - 1, 1), way = b >= a ? 1.0f : -1.0f;
    for (float m : must) {
        if ((m - a) * way <= 1e-3f || (b - m) * way <= 1e-3f) continue;
        // The nearest inner one goes there if it has not far to go, or else a new one comes in.
        size_t best = 0;
        float near_ = 0.45f * step;
        for (size_t i = 1; i + 1 < v.size(); ++i) if (std::fabs(v[i] - m) < near_) { near_ = std::fabs(v[i] - m); best = i; }
        if (best) v[best] = m;
        else v.insert(std::upper_bound(v.begin(), v.end(), m, [&](float x, float y) { return (y - x) * way > 0.0f; }), m);
    }
    return v;
}

std::vector<float> onceRound(int n, float from) {
    std::vector<float> v((size_t)n);
    for (int i = 0; i < n; ++i) v[(size_t)i] = from + TWO_PI * (float)i / (float)n;
    return v;
}

TfSheet loft(const TfShape& s, const std::vector<float>& us, const std::vector<float>& vs, bool wrap) {
    TfSheet o((int)vs.size(), (int)us.size(), wrap);
    for (int r = 0; r < o.rows; ++r)
        for (int c = 0; c < o.cols; ++c) {
            o.at(r, c) = s.pos(us[(size_t)c], vs[(size_t)r]);
            o.h[(size_t)o.id(r, c)] = s.hold(us[(size_t)c], vs[(size_t)r]);
        }
    return o;
}

TfSheet patch(const TfShape& on, int nu, int nv, const std::function<TfUV(float, float)>& where, float lift, bool rim) {
    const int e = rim ? 1 : 0;
    TfSheet o(nv + 2 * e, nu + 2 * e, false);
    for (int r = 0; r < o.rows; ++r)
        for (int c = 0; c < o.cols; ++c) {
            const int i = std::min(std::max(c - e, 0), nu - 1), k = std::min(std::max(r - e, 0), nv - 1);
            const bool edge = rim && (r == 0 || c == 0 || r == o.rows - 1 || c == o.cols - 1);
            const TfUV w = where((float)i / (float)(nu - 1), (float)k / (float)(nv - 1));
            o.at(r, c) = on.off(w.u, w.v, edge ? -0.0015f : lift);
            o.h[(size_t)o.id(r, c)] = on.hold(w.u, w.v);
            if (edge) o.ao[(size_t)o.id(r, c)] = 0.55f;
        }
    return o;
}

TfSheet band(const TfShape& on, const std::vector<float>& us, float v0, float v1, float lift) {
    TfSheet o(4, (int)us.size(), true);
    const float v[4] = { v0, v0, v1, v1 }, l[4] = { -0.003f, lift, lift, -0.003f };
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < o.cols; ++c) {
            o.at(r, c) = on.off(us[(size_t)c], v[r], l[r]);
            o.h[(size_t)o.id(r, c)] = on.hold(us[(size_t)c], v[r]);
        }
    o.crease[1] = o.crease[2] = 1;
    o.shade(0, 0.5f); o.shade(3, 0.6f);
    return o;
}

TfSheet slab(const TfShape& s, const std::vector<float>& us, const std::vector<float>& vs, float thick) {
    const int n = (int)us.size();
    TfSheet o((int)vs.size(), 2 * n, true);
    for (int r = 0; r < o.rows; ++r)
        for (int c = 0; c < n; ++c) {
            const float u = us[(size_t)c], v = vs[(size_t)r];
            const Vec3 p = s.pos(u, v);
            const size_t out = (size_t)o.id(r, c), in = (size_t)o.id(r, 2 * n - 1 - c);
            // Thinner towards the edges, or it would look like a plank.
            o.p[out] = p;
            o.p[in] = p - s.normal(u, v) * (thick * (c == 0 || c == n - 1 ? 0.35f : 1.0f));
            o.h[out] = o.h[in] = s.hold(u, v);
            o.ao[in] = 0.45f;
        }
    o.low = o.high = o.flat = true;
    return o;
}

TfSheet tube(const std::vector<TfBead>& line, int cols, const Vec3& side, bool lowCap, bool highCap) {
    const int n = (int)line.size();
    TfSheet o(n, cols, true);
    Vec3 x = side;
    for (int r = 0; r < n; ++r) {
        const TfBead& b = line[(size_t)r];
        const Vec3 d = normalizeSafe(line[(size_t)std::min(r + 1, n - 1)].p - line[(size_t)std::max(r - 1, 0)].p, Vec3(0, 1, 0));
        x = normalizeSafe(x - d * dot(x, d), std::fabs(d.x) < 0.9f ? normalize(cross(Vec3(1, 0, 0), d)) : Vec3(0, 0, 1));
        const Vec3 y = cross(d, x);
        for (int c = 0; c < cols; ++c) {
            const float a = TWO_PI * (float)c / (float)cols;
            o.at(r, c) = b.p + x * (b.rx * std::cos(a)) + y * (b.rz * std::sin(a));
            o.h[(size_t)o.id(r, c)] = b.h;
        }
    }
    o.low = lowCap; o.high = highCap;
    return o;
}

TfSheet ball(const Vec3& mid, const Vec3& k, const TfHold& h, int cols, int rows) {
    TfSheet o(rows, cols, true);
    for (int r = 0; r < rows; ++r) {
        const float b = -HALF_PI + PI * (float)(r + 1) / (float)(rows + 1), cb = std::cos(b);
        for (int c = 0; c < cols; ++c) {
            const float a = TWO_PI * (float)c / (float)cols;
            o.at(r, c) = mid + Vec3(k.x * cb * std::sin(a), k.y * std::sin(b), k.z * cb * std::cos(a));
            o.h[(size_t)o.id(r, c)] = h;
        }
    }
    o.low = o.high = true;
    return o;
}

TfSheet block(const Vec3& mid, const Vec3& half, const Quat& turn, const TfHold& h, float soft, int cols) {
    // Four rows, the outer two drawn in a little.
    TfSheet o(4, cols, true);
    const float y[4] = { -1.0f, -0.86f, 0.86f, 1.0f }, k[4] = { 0.84f, 1.0f, 1.0f, 0.84f };
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < cols; ++c) {
            const float a = TWO_PI * ((float)c + 0.5f) / (float)cols, s = std::sin(a), q = std::cos(a);
            const float d = k[r] * std::pow(std::pow(std::fabs(s), soft) + std::pow(std::fabs(q), soft), -1.0f / soft);
            o.at(r, c) = mid + rotate(turn, Vec3(half.x * s * d, half.y * y[r], half.z * q * d));
            o.h[(size_t)o.id(r, c)] = h;
        }
    o.low = o.high = true;
    return o;
}

// ---- sewing ----------------------------------------------------------------------------
namespace {
struct TfFinish { uint8_t rough, metal, tag; };
// The tags are skinned.hlsl's: skin that scatters, a wet eye, cloth with a nap, hair along its strands.
TfFinish finishOf(TfStuff s) {
    switch (s) {
    case TfStuff::Skin:    return { 140, 0, 101 };
    case TfStuff::Eye:     return { 40, 0, 103 };
    case TfStuff::Wool:    return { 242, 0, 102 };
    case TfStuff::Shiny:   return { 105, 0, 100 };
    case TfStuff::Leather: return { 112, 0, 100 };
    case TfStuff::Hair:    return { 150, 0, 4 };
    case TfStuff::Metal:   return { 80, 230, 100 };
    case TfStuff::Plastic: return { 90, 0, 100 };
    case TfStuff::Glass:   return { 22, 0, 100 };
    default:               return { 218, 0, 102 };
    }
}
uint8_t byteOf(float v) { return (uint8_t)clampf(v * 255.0f + 0.5f, 0.0f, 255.0f); }
} // namespace

void TfNeedle::put(int part, const Vec3& p, const Vec3& n, const Vec3& t, float u, float v, const Vec3& tone, float ao, const TfHold& h, const TfPaint& paint) {
    SkinVertex x;
    x.pos = p; x.nrm = n; x.col = paint.col * tone;
    x.col = Vec3(std::min(x.col.x, 1.0f), std::min(x.col.y, 1.0f), std::min(x.col.z, 1.0f));
    const TfFinish l = finishOf(paint.stuff);
    x.mat[0] = l.rough; x.mat[1] = l.metal; x.mat[2] = byteOf(ao); x.mat[3] = l.tag;
    // Bytes that come to 255 exactly: what rounding leaves over goes to the strongest.
    int left = 255, top = 0;
    for (int i = 0; i < 4; ++i) {
        const int w = (int)(h.w[i] * 255.0f + 0.5f);
        x.bone[i] = (uint8_t)h.bone[i]; x.weight[i] = (uint8_t)w; left -= w;
        if (h.w[i] > h.w[top]) top = i;
    }
    x.weight[top] = (uint8_t)((int)x.weight[top] + left);
    x.uv[0] = u; x.uv[1] = v;
    x.tan[0] = (int8_t)(127.0f * t.x); x.tan[1] = (int8_t)(127.0f * t.y); x.tan[2] = (int8_t)(127.0f * t.z); x.tan[3] = 1;
    m_out.part[part].v.push_back(x);
    m_held[part].push_back(h);
}

void TfNeedle::sew(const char* name, int layer, const TfSheet& s, const TfPaint& paint) {
    sew(name, layer, s, [&](int, int) { return &paint; });
}

void TfNeedle::sew(const char* name, int layer, const TfSheet& s, const TfPainter& paint) {
    const int cells = s.cells(), n = s.rows * s.cols;
    // The middles of the two ends, if they close on one.
    Vec3 mid[2], midTone[2], midN[2];
    TfHold midHold[2];
    float midAo[2] = { 0, 0 };
    const float share = 1.0f / (float)s.cols;
    for (int e = 0; e < 2; ++e) {
        TfHold h;
        for (int c = 0; c < s.cols; ++c) {
            const size_t i = (size_t)s.id(e ? s.rows - 1 : 0, c);
            mid[e] += s.p[i] * share; midTone[e] += s.tone[i] * share; midAo[e] += s.ao[i] * share;
            for (int k = 0; k < 4; ++k) h.add(s.h[i].bone[k], s.h[i].w[k]);
        }
        midHold[e] = h.even();
    }
    // Every point has a side below it and one above, which are one unless there is an edge.
    std::vector<Vec3> below((size_t)n), above((size_t)n);
    struct Tri { int a, b, c, row, col; };           // points, or n and n + 1 for the middles
    std::vector<Tri> tris;
    auto at = [&](int i) { return i < n ? s.p[(size_t)i] : mid[i - n]; };
    auto tri = [&](int a, int b, int c, int row, int col) {
        const Vec3 g = cross(at(b) - at(a), at(c) - at(a));
        if (lengthSq(g) < 1e-14f) return;
        tris.push_back({ a, b, c, row, col });
        for (int i : { a, b, c }) (i >= n ? midN[i - n] : (i / s.cols > row ? below : above)[(size_t)i]) += g;
    };
    for (int r = 0; r + 1 < s.rows; ++r)
        for (int c = 0; c < cells; ++c) {
            const int a = s.id(r, c), b = s.id(r, c + 1), d = s.id(r + 1, c), e = s.id(r + 1, c + 1);
            // The shorter of the two diagonals follows a round thing better.
            if (lengthSq(at(a) - at(e)) <= lengthSq(at(b) - at(d))) { tri(a, b, e, r, c); tri(a, e, d, r, c); }
            else { tri(a, b, d, r, c); tri(b, e, d, r, c); }
        }
    for (int e = 0; e < 2; ++e) {
        if (!(e ? s.high : s.low)) continue;
        const int r = e ? s.rows - 1 : 0, row = e ? s.rows - 1 : -1;
        if (s.flat) {
            for (int c = 0; c + 1 < s.cols / 2; ++c) {
                const int a = s.id(r, c), b = s.id(r, c + 1), d = s.id(r, s.cols - 1 - c), f = s.id(r, s.cols - 2 - c);
                if (e) { tri(a, b, f, row, c); tri(a, f, d, row, c); }
                else { tri(b, a, d, row, c); tri(b, d, f, row, c); }
            }
        } else for (int c = 0; c < cells; ++c) {
            if (e) tri(s.id(r, c), s.id(r, c + 1), n + 1, row, c);
            else tri(s.id(r, c + 1), s.id(r, c), n, row, c);
        }
    }
    if (s.wrap && s.low && s.high) {
        // Whichever way it was wound, what is closed looks outwards.
        double vol = 0.0;
        for (const Tri& t : tris) vol += (double)dot(at(t.a), cross(at(t.b), at(t.c)));
        if (vol < 0.0) {
            for (Tri& t : tris) std::swap(t.b, t.c);
            for (int i = 0; i < n; ++i) { below[(size_t)i] = -below[(size_t)i]; above[(size_t)i] = -above[(size_t)i]; }
            for (Vec3& m : midN) m = -m;
        }
    }
    TfPiece piece;
    piece.name = name; piece.layer = layer; piece.closed = s.wrap && s.low && s.high;
    for (int k = 0; k < 2; ++k) piece.from[k] = (uint32_t)m_out.part[k].idx.size();
    // Metres along the sheet, for whatever detail the shader lays on it.
    std::vector<float> us((size_t)n), vs((size_t)n);
    for (int i = 0; i < n; ++i) {
        us[(size_t)i] = i % s.cols ? us[(size_t)i - 1] + length(at(i) - at(i - 1)) : 0.0f;
        vs[(size_t)i] = i >= s.cols ? vs[(size_t)(i - s.cols)] + length(at(i) - at(i - s.cols)) : 0.0f;
    }
    // A corner is made once for every paint and side it is used with.
    std::unordered_map<uint64_t, uint32_t> made;
    std::vector<const TfPaint*> seen;
    for (const Tri& t : tris) {
        const TfPaint* p = paint(t.row, t.col);
        if (!p) { piece.closed = false; continue; }
        size_t pi = 0;
        while (pi < seen.size() && seen[pi] != p) ++pi;
        if (pi == seen.size()) seen.push_back(p);
        const int part = p->dye ? 1 : 0;
        for (int i : { t.a, t.b, t.c }) {
            const bool middle = i >= n;
            const int r = middle ? 0 : i / s.cols, c = middle ? 0 : i % s.cols;
            const bool edge = !middle && s.crease[(size_t)r] != 0, under = r > t.row;
            const uint64_t key = ((uint64_t)pi << 40) | ((uint64_t)(edge ? (under ? 1 : 2) : 0) << 36) | (uint64_t)i;
            auto had = made.find(key);
            if (had == made.end()) {
                had = made.emplace(key, (uint32_t)m_out.part[part].v.size()).first;
                if (middle) {
                    const int e = i - n;
                    const Vec3 nn = normalizeSafe(midN[e], Vec3(0, e ? 1.0f : -1.0f, 0));
                    put(part, mid[e], nn, normalizeSafe(cross(nn, Vec3(0.3f, 0.2f, 0.9f)), Vec3(1, 0, 0)), 0, 0, midTone[e], midAo[e], midHold[e], *p);
                } else {
                    const size_t k = (size_t)i;
                    const Vec3 nn = normalizeSafe(edge ? (under ? below : above)[k] : below[k] + above[k], Vec3(0, 1, 0));
                    const Vec3 du = s.wrap ? s.at(r, c + 1) - s.at(r, c - 1) : s.at(r, std::min(c + 1, s.cols - 1)) - s.at(r, std::max(c - 1, 0));
                    put(part, s.p[k], nn, normalizeSafe(du - nn * dot(du, nn), normalizeSafe(cross(Vec3(0, 1, 0), nn), Vec3(1, 0, 0))), us[k], vs[k], s.tone[k], s.ao[k], s.h[k], *p);
                }
            }
            m_out.part[part].idx.push_back(had->second);
        }
    }
    for (int k = 0; k < 2; ++k) piece.to[k] = (uint32_t)m_out.part[k].idx.size();
    if (piece.to[0] > piece.from[0] || piece.to[1] > piece.from[1]) m_out.pieces.push_back(piece);
}

void TfNeedle::finish(const std::function<void(Vec3&, const TfHold&)>& move) {
    for (int k = 0; k < 2; ++k)
        for (size_t i = 0; i < m_out.part[k].v.size(); ++i) move(m_out.part[k].v[i].pos, m_held[k][i]);
}

} // namespace tfolk
} // namespace pm
