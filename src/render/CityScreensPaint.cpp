// CityScreensPaint.cpp - filling outlines, setting text, and what is done to the whole picture.
#include "CityScreensPaint.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {

Canvas::Canvas(int w, int h) : m_w(w), m_h(h), m_unit((float)std::min(w, h)), m_px((size_t)w * (size_t)h * 4, 255), m_cover((size_t)w + 2) {
    m_clip[0] = 0; m_clip[1] = 0; m_clip[2] = w; m_clip[3] = h;
}

Canvas::Hold Canvas::turned(float x, float y, float angle, float sx, float sy) {
    float b[6];
    for (int i = 0; i < 6; ++i) b[i] = m_m[i];
    if (sy == 0) sy = std::fabs(sx);
    const float c = std::cos(angle), s = std::sin(angle), a[6] = { c * sx, -s * sy, x, s * sx, c * sy, y };
    m_m[0] = b[0] * a[0] + b[1] * a[3]; m_m[1] = b[0] * a[1] + b[1] * a[4]; m_m[2] = b[0] * a[2] + b[1] * a[5] + b[2];
    m_m[3] = b[3] * a[0] + b[4] * a[3]; m_m[4] = b[3] * a[1] + b[4] * a[4]; m_m[5] = b[3] * a[2] + b[4] * a[5] + b[5];
    return Hold{ *this, { b[0], b[1], b[2], b[3], b[4], b[5] } };
}
Canvas::Window Canvas::window(float x, float y, float w, float h) {
    const int r[4] = { m_clip[0], m_clip[1], m_clip[2], m_clip[3] };
    const Pt a = to({ x, y }), b = to({ x + w, y + h });
    m_clip[0] = std::max(m_clip[0], (int)std::lround(std::min(a.x, b.x))); m_clip[1] = std::max(m_clip[1], (int)std::lround(std::min(a.y, b.y)));
    m_clip[2] = std::min(m_clip[2], (int)std::lround(std::max(a.x, b.x))); m_clip[3] = std::min(m_clip[3], (int)std::lround(std::max(a.y, b.y)));
    return Window{ *this, { r[0], r[1], r[2], r[3] } };
}

void Canvas::add(const Pt* p, size_t n) {
    if (n < 3) return;
    // Every outline runs the same way round, so two that overlap make one shape.
    float area = 0;
    std::vector<Pt> q(n);
    for (size_t i = 0; i < n; ++i) q[i] = to(p[i]);
    for (size_t i = 0; i < n; ++i) { const Pt &a = q[i], &b = q[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
    const int way = area >= 0 ? 1 : -1;
    for (size_t i = 0; i < n; ++i) {
        const Pt &a = q[i], &b = q[(i + 1) % n];
        if (a.y == b.y) continue;
        if (a.y < b.y) m_edges.push_back({ a.x, a.y, b.x, b.y, way });
        else m_edges.push_back({ b.x, b.y, a.x, a.y, -way });
    }
}

void Canvas::done(const Paint& k) {
    if (m_edges.empty()) return;
    float lo = 1e9f, hi = -1e9f;
    for (const Edge& e : m_edges) { lo = std::min(lo, e.y0); hi = std::max(hi, e.y1); }
    const int y0 = std::max(m_clip[1], (int)std::floor(lo)), y1 = std::min(m_clip[3], (int)std::ceil(hi));
    constexpr int kSub = 4;
    struct Cross { float x; int way; };
    static thread_local std::vector<Cross> hits;
    static thread_local std::vector<int> live;
    std::sort(m_edges.begin(), m_edges.end(), [](const Edge& a, const Edge& b) { return a.y0 < b.y0; });
    live.clear();
    size_t fresh = 0;
    // The paint, in pixels.
    const Pt p = to(k.p), q = k.kind == Paint::Round ? Pt{} : to(k.q);
    const float scale = std::sqrt(std::fabs(m_m[0] * m_m[4] - m_m[1] * m_m[3])) * m_unit;
    const float dx = q.x - p.x, dy = q.y - p.y, one = 1.0f / std::max(dx * dx + dy * dy, 1e-6f), radius = 1.0f / std::max(k.q.x * scale, 1e-3f);
    const float fx0 = (float)m_clip[0], fx1 = (float)m_clip[2];
    for (int y = y0; y < y1; ++y) {
        int from = m_w, to_ = 0;
        while (fresh < m_edges.size() && m_edges[fresh].y0 < (float)(y + 1)) live.push_back((int)fresh++);
        live.erase(std::remove_if(live.begin(), live.end(), [&](int i) { return m_edges[(size_t)i].y1 <= (float)y; }), live.end());
        if (live.empty()) continue;
        for (int s = 0; s < kSub; ++s) {
            const float at = (float)y + ((float)s + .5f) / (float)kSub;
            hits.clear();
            for (int i : live) {
                const Edge& e = m_edges[(size_t)i];
                if (at < e.y0 || at >= e.y1) continue;
                hits.push_back({ e.x0 + (e.x1 - e.x0) * (at - e.y0) / (e.y1 - e.y0), e.way });
            }
            std::sort(hits.begin(), hits.end(), [](const Cross& a, const Cross& b) { return a.x < b.x; });
            int wind = 0;
            float start = 0;
            for (const Cross& h : hits) {
                if (wind == 0) start = h.x;
                wind += h.way;
                if (wind != 0) continue;
                const float a = clampf(start, fx0, fx1), b = clampf(h.x, fx0, fx1);
                if (b <= a) continue;
                const int ia = (int)a, ib = std::min((int)b, m_w - 1);
                from = std::min(from, ia); to_ = std::max(to_, ib + 1);
                if (ia == ib) { m_cover[(size_t)ia] += b - a; continue; }
                m_cover[(size_t)ia] += (float)(ia + 1) - a;
                for (int x = ia + 1; x < ib; ++x) m_cover[(size_t)x] += 1.0f;
                m_cover[(size_t)ib] += b - (float)ib;
            }
        }
        uint8_t* line = row(y);
        painted += std::max(0, to_ - from);
        for (int x = from; x < to_; ++x) {
            const float c = m_cover[(size_t)x] * (1.0f / (float)kSub);
            m_cover[(size_t)x] = 0;
            if (c <= .003f) continue;
            float t = 0;
            if (k.kind == Paint::Slope) t = saturate((((float)x + .5f - p.x) * dx + ((float)y + .5f - p.y) * dy) * one);
            else if (k.kind == Paint::Round) t = saturate(std::hypot((float)x + .5f - p.x, (float)y + .5f - p.y) * radius);
            if (k.light && k.kind == Paint::Round) t = 1 - (1 - t) * (1 - t);
            const float solid = std::min(c, 1.0f) * (k.ta + (k.tb - k.ta) * t);
            uint8_t* o = line + x * 4;
            const float col[3] = { k.a.x + (k.b.x - k.a.x) * t, k.a.y + (k.b.y - k.a.y) * t, k.a.z + (k.b.z - k.a.z) * t };
            for (int i = 0; i < 3; ++i) {
                const float was = (float)o[i], v = k.light ? was + 255.0f * col[i] * solid * (1 - was * (1.0f / 510.0f)) : was
                    + (255.0f * col[i] - was) * solid;
                o[i] = (uint8_t)clampf(v + .5f, 0, 255);
            }
        }
    }
    m_edges.clear();
}

void Canvas::fill(const Paint& p) {
    Hold h = turned(0, 0);
    m_m[0] = m_m[4] = 1; m_m[1] = m_m[2] = m_m[3] = m_m[5] = 0;
    rect(-.01f, -.01f, W() + .02f, H() + .02f, p);
}
void Canvas::rect(float x, float y, float w, float h, const Paint& p) {
    const Pt q[4] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } };
    add(q, 4); done(p);
}
void Canvas::pill(float x, float y, float w, float h, float r, const Paint& p) {
    r = std::min(r, .5f * std::min(w, h));
    std::vector<Pt> q;
    const Pt c[4] = { { x + w - r, y + h - r }, { x + r, y + h - r }, { x + r, y + r }, { x + w - r, y + r } };
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i <= 5; ++i) { const float a = HALF_PI * ((float)k + (float)i / 5.0f);
            q.push_back({ c[k].x + std::cos(a) * r, c[k].y + std::sin(a) * r }); }
    add(q.data(), q.size()); done(p);
}
void Canvas::oval(float x, float y, float rx, float ry, const Paint& p, float angle) {
    const float size = std::max(rx, ry) * m_unit * std::hypot(m_m[0], m_m[3]);
    const int n = std::max(8, std::min(56, (int)(6 + 3.0f * std::sqrt(size))));
    std::vector<Pt> q((size_t)n);
    const float c = std::cos(angle), s = std::sin(angle);
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n, u = std::cos(a) * rx, v = std::sin(a) * ry;
        q[(size_t)i] = { x + u * c - v * s, y + u * s + v * c };
    }
    add(q.data(), q.size()); done(p);
}
void Canvas::ring(float x, float y, float r, float thick, const Paint& p, float from, float to) {
    const int n = std::max(4, (int)((to - from) / TWO_PI * (14 + 3.0f * std::sqrt(r * m_unit))));
    for (int i = 0; i < n; ++i) {
        const float a = from + (to - from) * (float)i / (float)n, b = from + (to - from) * (float)(i + 1) / (float)n, o = r + .5f * thick,
            u = r - .5f * thick;
        const Pt q[4] = { { x + std::cos(a) * o, y + std::sin(a) * o }, { x + std::cos(b) * o, y + std::sin(b) * o },
            { x + std::cos(b) * u, y + std::sin(b) * u }, { x + std::cos(a) * u, y + std::sin(a) * u } };
        add(q, 4);
    }
    done(p);
}
void Canvas::poly(const std::vector<Pt>& p, const Paint& k) { add(p.data(), p.size()); done(k); }
void Canvas::line(const std::vector<Pt>& p, float thick, const Paint& k, bool closed) {
    const float r = .5f * thick;
    const size_t n = p.size(), segs = closed ? n : n - 1;
    for (size_t i = 0; n > 1 && i < segs; ++i) {
        const Pt &a = p[i], &b = p[(i + 1) % n];
        const float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
        if (len < 1e-6f) continue;
        // One capsule: the round ends are the joints.
        std::vector<Pt> q;
        const float at = std::atan2(dy, dx);
        const int m = thick * m_unit > 5 ? 5 : 3;
        for (int j = 0; j <= m; ++j) { const float e = at + HALF_PI + PI * (float)j / (float)m;
            q.push_back({ a.x + std::cos(e) * r, a.y + std::sin(e) * r }); }
        for (int j = 0; j <= m; ++j) { const float e = at - HALF_PI + PI * (float)j / (float)m;
            q.push_back({ b.x + std::cos(e) * r, b.y + std::sin(e) * r }); }
        add(q.data(), q.size());
    }
    done(k);
}
std::vector<Pt> Canvas::smooth(const std::vector<Pt>& p, bool closed, int each) {
    std::vector<Pt> out;
    const int n = (int)p.size();
    if (n < 3) return p;
    auto at = [&](int i) { return closed ? p[(size_t)(((i % n) + n) % n)] : p[(size_t)std::max(0, std::min(n - 1, i))]; };
    for (int i = 0; i < (closed ? n : n - 1); ++i) {
        const Pt a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
        for (int k = 0; k < each; ++k) {
            const float t = (float)k / (float)each, t2 = t * t, t3 = t2 * t;
            const float wa = -.5f * t3 + t2 - .5f * t, wb = 1.5f * t3 - 2.5f * t2 + 1, wc = -1.5f * t3 + 2 * t2 + .5f * t, wd = .5f * t3 - .5f * t2;
            out.push_back({ a.x * wa + b.x * wb + c.x * wc + d.x * wd, a.y * wa + b.y * wb + c.y * wc + d.y * wd });
        }
    }
    if (!closed) out.push_back(p.back());
    return out;
}
void Canvas::blob(const std::vector<Pt>& p, const Paint& k) { poly(smooth(p, true), k); }
void Canvas::star(float x, float y, float r, float inner, int points, const Paint& k, float angle) {
    std::vector<Pt> q;
    for (int i = 0; i < 2 * points; ++i) {
        const float a = angle - HALF_PI + PI * (float)i / (float)points, d = (i & 1) ? inner : r;
        q.push_back({ x + std::cos(a) * d, y + std::sin(a) * d });
    }
    poly(q, k);
}

float Canvas::text(const char* s, float x, float y, float high, Look l, const Paint& k, At at) {
    if (at == At::Middle && m_m[1] == 0 && m_m[0] == 1 && m_m[2] == 0) {      // a centred line never leaves the picture
        const float room = 1.92f * std::min(x, W() - x), wide = signtype::measure(s, signtype::face(l), high);
        if (room > 0 && wide > room) high *= std::max(.5f, room / wide);
    }
    const signtype::Face& f = signtype::face(l);
    static thread_local std::vector<signtype::Quad> q;
    q.clear();
    const signtype::Set set = signtype::compose(s, f, high, high * m_unit > 18 ? 24 : 12);
    signtype::outline(set, f, high, q);
    const float left = x - (at == At::Middle ? .5f : at == At::Right ? 1.0f : 0.0f) * set.width;
    for (const signtype::Quad& o : q) {
        const Pt p[4] = { { left + o.p[0].x, y - o.p[0].y }, { left + o.p[1].x, y - o.p[1].y }, { left + o.p[2].x, y - o.p[2].y },
            { left + o.p[3].x, y - o.p[3].y } };
        add(p, 4);
    }
    done(k);
    return set.width;
}
float Canvas::fitted(const char* s, float x, float y, float width, float most, Look l, const Paint& k, At at) {
    const float h = signtype::fit(s, signtype::face(l), width, most);
    text(s, x, y, h, l, k, at);
    return h;
}
float Canvas::story(const char* s, float x, float y, float width, float high, Look l, const Paint& k, At at, float lead) {
    for (const std::string& one : signtype::wrap(s, signtype::face(l), high, width)) { text(one.c_str(), x, y, high, l, k, at); y += lead * high; }
    return y - lead * high;
}

void Canvas::vignette(float strong) {
    for (int y = 0; y < m_h; ++y) {
        uint8_t* o = row(y);
        const float v = ((float)y + .5f) / (float)m_h * 2 - 1;
        for (int x = 0; x < m_w; ++x, o += 4) {
            const float u = ((float)x + .5f) / (float)m_w * 2 - 1, k = 1 - strong * saturate(.5f * (u * u + v * v) - .18f);
            for (int i = 0; i < 3; ++i) o[i] = (uint8_t)((float)o[i] * k);
        }
    }
}
void Canvas::grain(float strong, uint32_t seed) {
    uint32_t s = seed * 2654435761u + 1;
    const int by = (int)(strong * 128.0f);
    if (by < 1) return;
    for (size_t i = 0; i + 3 < m_px.size(); i += 4) {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        const int d = (int)(s % (uint32_t)(2 * by + 1)) - by;
        for (int c = 0; c < 3; ++c) m_px[i + (size_t)c] = (uint8_t)std::max(0, std::min(255, (int)m_px[i + (size_t)c] + d));
    }
}
void Canvas::scan(float strong, float phase) {
    for (int y = 0; y < m_h; ++y) {
        const float roll = .5f + .5f * std::sin(TWO_PI * ((float)y / (float)m_h - phase)),
            k = 1 - strong * ((y & 1) ? .7f : 0.0f) - strong * .35f * roll;
        uint8_t* o = row(y);
        for (int x = 0; x < m_w * 4; ++x) if ((x & 3) != 3) o[x] = (uint8_t)((float)o[x] * k);
    }
}
void Canvas::over(const Canvas& b, float how, int way) {
    if (b.m_w != m_w || b.m_h != m_h) return;
    how = saturate(how);
    if (way == 0) {
        const int k = (int)(how * 256.0f);
        for (size_t i = 0; i < m_px.size(); ++i) m_px[i] = (uint8_t)(((int)m_px[i] * (256 - k) + (int)b.m_px[i] * k) >> 8);
        return;
    }
    if (way == 1) {                                                 // from the right, pushing
        const int n = (int)(ease(how) * (float)m_w);
        for (int y = 0; y < m_h; ++y) {
            uint8_t* o = row(y);
            const uint8_t* from = &b.m_px[(size_t)y * (size_t)m_w * 4];
            std::copy(o + n * 4, o + m_w * 4, o);
            std::copy(from, from + n * 4, o + (m_w - n) * 4);
        }
        return;
    }
    for (int y = 0; y < m_h; ++y) {                                 // slats, turning one after another
        const int slat = m_h / 9 + 1, in = (int)(saturate(how * 1.6f - .6f * (float)(y / slat) / 9.0f) * (float)slat);
        if (y % slat < in) std::copy(&b.m_px[(size_t)y * (size_t)m_w * 4], &b.m_px[(size_t)y * (size_t)m_w * 4] + m_w * 4, row(y));
    }
}
Vec3 Canvas::mean() const {
    Vec3 sum;
    int n = 0;
    for (int y = 4; y < m_h; y += 9)
        for (int x = 4; x < m_w; x += 9, ++n) {
            const uint8_t* o = &m_px[((size_t)y * (size_t)m_w + (size_t)x) * 4];
            auto lin = [](uint8_t v) { const float f = (float)v / 255.0f; return f * f; };
            sum = sum + Vec3(lin(o[0]), lin(o[1]), lin(o[2]));
        }
    return n ? sum * (1.0f / (float)n) : sum;
}

} // namespace cityscreen
} // namespace pm
