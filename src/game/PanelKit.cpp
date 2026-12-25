// =============================================================================
//  PanelKit.cpp - see PanelKit.h.
// =============================================================================
#include "PanelKit.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace pm {

// --------------------------------------------------------------- polygons ---
float polyArea(const Poly& p) {
    float a = 0.0f;
    for (size_t i = 0; i < p.size(); ++i) {
        const P2 &s = p[i], &t = p[(i + 1) % p.size()];
        a += s.u * t.v - t.u * s.v;
    }
    return 0.5f * a;
}

Poly rectPoly(float u0, float u1, float v0, float v1) {
    if (u0 > u1) std::swap(u0, u1);
    if (v0 > v1) std::swap(v0, v1);
    return { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 } };
}

Poly roundPoly(float u, float v, float r, int sides) {
    Poly p;
    for (int i = 0; i < sides; ++i) {
        const float a = TWO_PI * (float)i / (float)sides;
        p.push_back({ u + r * std::cos(a), v + r * std::sin(a) });
    }
    return p;
}

Poly hullPoly(std::vector<P2> pts) {
    std::sort(pts.begin(), pts.end(), [](const P2& a, const P2& b) { return a.u < b.u || (a.u == b.u && a.v < b.v); });
    Poly h;
    auto turn = [](const P2& a, const P2& b, const P2& c) { return (b.u - a.u) * (c.v - a.v) - (b.v - a.v) * (c.u - a.u); };
    for (int pass = 0; pass < 2; ++pass) {
        const size_t base = h.size();
        for (const P2& p : pts) {
            while (h.size() >= base + 2 && turn(h[h.size() - 2], h.back(), p) <= 1.0e-6f) h.pop_back();
            h.push_back(p);
        }
        h.pop_back();
        std::reverse(pts.begin(), pts.end());
    }
    return h;
}

Poly halfPoly(const Poly& p, const P2& a, const P2& b) {
    auto side = [&](const P2& q) { return (b.u - a.u) * (q.v - a.v) - (b.v - a.v) * (q.u - a.u); };
    Poly out;
    for (size_t i = 0; i < p.size(); ++i) {
        const P2 &s = p[i], &t = p[(i + 1) % p.size()];
        const float ds = side(s), dt = side(t);
        if (ds >= 0.0f) out.push_back(s);
        if ((ds > 0.0f && dt < 0.0f) || (ds < 0.0f && dt > 0.0f)) {
            const float k = ds / (ds - dt);
            out.push_back({ s.u + (t.u - s.u) * k, s.v + (t.v - s.v) * k });
        }
    }
    return out;
}

Poly clipPoly(const Poly& p, const Poly& by) {
    Poly out = p;
    for (size_t i = 0; i < by.size() && !out.empty(); ++i) out = halfPoly(out, by[i], by[(i + 1) % by.size()]);
    return out;
}

Poly insetPoly(const Poly& p, float by) {
    Poly out = p;
    for (size_t i = 0; i < p.size() && !out.empty(); ++i) {
        const P2 &a = p[i], &b = p[(i + 1) % p.size()];
        const float l = std::sqrt(sq(b.u - a.u) + sq(b.v - a.v));
        if (l < 1.0e-6f) continue;
        const P2 n = { -(b.v - a.v) / l * by, (b.u - a.u) / l * by };
        out = halfPoly(out, { a.u + n.u, a.v + n.v }, { b.u + n.u, b.v + n.v });
    }
    return out;
}

Poly roundedRect(float hu, float hv, float r) {
    r = std::min(r, std::min(hu, hv) * 0.98f);
    Poly p;
    const float cu[4] = { hu - r, -hu + r, -hu + r, hu - r }, cv[4] = { hv - r, hv - r, -hv + r, -hv + r };
    for (int c = 0; c < 4; ++c)
        for (int k = 0; k < 3; ++k) {
            const float a = HALF_PI * ((float)c + 0.5f * (float)k);
            p.push_back({ cu[c] + r * std::cos(a), cv[c] + r * std::sin(a) });
        }
    return p;
}

// ------------------------------------------------------------------- pen ---
uint32_t PanelPen::vert(const Vec3& p, const Vec3& n, float u, float v, const Vec3& c) {
    SimpleVertex s;
    s.pos = o + rotate(q, p);
    s.nrm = rotate(q, normalizeSafe(n, Vec3(0, 1, 0)));
    s.col = c;
    s.uv[0] = u;
    s.uv[1] = -v;                         // up on a shape is up in the picture
    mesh->verts.push_back(s);
    return (uint32_t)mesh->verts.size() - 1;
}

void PanelPen::sheet(const PanelSheet& s) {
    if (s.outline.size() < 3) return;
    float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
    for (const P2& p : s.outline) { u0 = std::min(u0, p.u); u1 = std::max(u1, p.u); v0 = std::min(v0, p.v); v1 = std::max(v1, p.v); }
    const int nu = std::max(1, (int)std::ceil((u1 - u0) / s.cell - 0.01f)), nv = std::max(1, (int)std::ceil((v1 - v0) / s.cell - 0.01f));

    // The grid, less what is outside, less the holes: convex pieces all the way.
    std::vector<Poly> pieces;
    for (int j = 0; j < nv; ++j)
        for (int i = 0; i < nu; ++i) {
            const Poly c = clipPoly(rectPoly(lerpf(u0, u1, (float)i / nu), lerpf(u0, u1, (float)(i + 1) / nu), lerpf(v0, v1, (float)j / nv), lerpf(v0, v1, (float)(j + 1) / nv)), s.outline);
            if (c.size() >= 3 && polyArea(c) > 1.0e-6f) pieces.push_back(c);
        }
    for (const Poly& h : s.holes) {
        std::vector<Poly> left;
        for (const Poly& p : pieces) {
            const Poly in = clipPoly(p, h);
            if (in.size() < 3 || polyArea(in) < 1.0e-6f) { left.push_back(p); continue; }
            Poly rest = p;
            for (size_t i = 0; i < h.size() && rest.size() >= 3; ++i) {
                const P2 &a = h[i], &b = h[(i + 1) % h.size()];
                const Poly off = halfPoly(rest, b, a);
                if (off.size() >= 3 && polyArea(off) > 1.0e-6f) left.push_back(off);
                rest = halfPoly(rest, a, b);
            }
        }
        pieces.swap(left);
    }

    const float e = 0.004f;
    auto du = [&](float u, float v) { return s.at(u + e, v) - s.at(u - e, v); };
    auto dv = [&](float u, float v) { return s.at(u, v + e) - s.at(u, v - e); };
    // Which way round is out is asked once, in the middle: an arch turns over.
    P2 mid;
    for (const P2& p : s.outline) { mid.u += p.u / (float)s.outline.size(); mid.v += p.v / (float)s.outline.size(); }
    const float way = dot(cross(du(mid.u, mid.v), dv(mid.u, mid.v)), s.out) < 0.0f ? -1.0f : 1.0f;
    auto normal = [&](float u, float v) { return normalizeSafe(cross(du(u, v), dv(u, v)) * way, s.out); };
    // Shared corners are one vertex, so a bent sheet stays closed and smooth.
    std::map<std::pair<int, int>, std::pair<uint32_t, uint32_t>> seen;
    auto corner = [&](const P2& p) {
        const std::pair<int, int> key((int)std::lround(p.u * 4000.0f), (int)std::lround(p.v * 4000.0f));
        auto it = seen.find(key);
        if (it != seen.end()) return it->second;
        const Vec3 x = s.at(p.u, p.v), n = normal(p.u, p.v);
        const uint32_t a = vert(x, n, p.u, p.v, col), b = vert(x - n * s.thick, n * -1.0f, p.u, p.v, s.back);
        return seen[key] = std::make_pair(a, b);
    };
    for (const Poly& p : pieces) {
        std::vector<std::pair<uint32_t, uint32_t>> c;
        for (const P2& t : p) c.push_back(corner(t));
        for (size_t i = 1; i + 1 < c.size(); ++i) {
            for (uint32_t k : { c[0].first, c[i].first, c[i + 1].first }) mesh->idx.push_back(k);
            for (uint32_t k : { c[0].second, c[i + 1].second, c[i].second }) mesh->idx.push_back(k);
        }
    }

    // The rim: wherever a piece's side lies on the outline's or on a hole's.
    struct Side { P2 a, b; float away; };
    std::vector<Side> sides;
    for (size_t i = 0; i < s.outline.size(); ++i) sides.push_back({ s.outline[i], s.outline[(i + 1) % s.outline.size()], 1.0f });
    for (const Poly& h : s.holes) for (size_t i = 0; i < h.size(); ++i) sides.push_back({ h[i], h[(i + 1) % h.size()], -1.0f });
    for (const Poly& p : pieces)
        for (size_t i = 0; i < p.size(); ++i) {
            const P2 &a = p[i], &b = p[(i + 1) % p.size()];
            if (sq(a.u - b.u) + sq(a.v - b.v) < 1.0e-7f) continue;
            for (const Side& r : sides) {
                const float lu = r.b.u - r.a.u, lv = r.b.v - r.a.v, l = std::sqrt(lu * lu + lv * lv);
                if (l < 1.0e-6f) continue;
                auto on = [&](const P2& t) {
                    const float along = ((t.u - r.a.u) * lu + (t.v - r.a.v) * lv) / l;
                    return std::fabs((t.v - r.a.v) * lu - (t.u - r.a.u) * lv) / l < 2.0e-4f && along > -2.0e-4f && along < l + 2.0e-4f;
                };
                if (!on(a) || !on(b)) continue;
                // To the right of a counter-clockwise side is out of the outline, and into the metal round a hole.
                const float nu2 = lv / l * r.away, nv2 = -lu / l * r.away;
                const P2 m = { 0.5f * (a.u + b.u), 0.5f * (a.v + b.v) };
                const Vec3 n = du(m.u, m.v) * nu2 + dv(m.u, m.v) * nv2;
                const Vec3 xa = s.at(a.u, a.v), xb = s.at(b.u, b.v), ba = normal(a.u, a.v) * s.thick, bb = normal(b.u, b.v) * s.thick;
                // The picture goes on over the edge.
                const float eu = nu2 * s.thick, ev = nv2 * s.thick;
                const uint32_t k0 = vert(xa, n, a.u, a.v, col), k1 = vert(xb, n, b.u, b.v, col);
                const uint32_t k2 = vert(xb - bb, n, b.u + eu, b.v + ev, col), k3 = vert(xa - ba, n, a.u + eu, a.v + ev, col);
                for (uint32_t k : { k0, k1, k2, k0, k2, k3 }) mesh->idx.push_back(k);
                break;
            }
        }
}

void PanelPen::box(const Vec3& lo, const Vec3& hi, float r) {
    const float a[3] = { lo.x, lo.y, lo.z }, b[3] = { hi.x, hi.y, hi.z };
    r = std::min(r, 0.49f * std::min(b[0] - a[0], std::min(b[1] - a[1], b[2] - a[2])));
    std::vector<float> cut[3];
    for (int k = 0; k < 3; ++k) {
        const float p = a[k] + r, s = b[k] - r;
        if (r > 0.0f) cut[k].push_back(a[k]);
        const int n = std::max(1, (int)std::ceil((s - p) / cell - 0.01f));
        for (int i = 0; i <= n; ++i) cut[k].push_back(lerpf(p, s, (float)i / n));
        if (r > 0.0f) cut[k].push_back(b[k]);
    }
    for (int ax = 0; ax < 3; ++ax) {
        const int iu = (ax + 1) % 3, iv = (ax + 2) % 3;
        for (int s = 0; s < 2; ++s) {
            const uint32_t base = (uint32_t)mesh->verts.size();
            for (float v : cut[iv])
                for (float u : cut[iu]) {
                    float p[3];
                    p[ax] = s ? b[ax] : a[ax];
                    p[iu] = u;
                    p[iv] = v;
                    Vec3 x(p[0], p[1], p[2]), n;
                    (ax == 0 ? n.x : ax == 1 ? n.y : n.z) = s ? 1.0f : -1.0f;
                    if (r > 0.0f) {
                        const Vec3 in(clampf(x.x, lo.x + r, hi.x - r), clampf(x.y, lo.y + r, hi.y - r), clampf(x.z, lo.z + r, hi.z - r));
                        n = normalize(x - in);
                        x = in + n * r;
                    }
                    // Round an edge the way is an eighth of a turn, not the whole radius.
                    const float iu0 = clampf(u, a[iu] + r, b[iu] - r), iv0 = clampf(v, a[iv] + r, b[iv] - r);
                    vert(x, n, iu0 + (u - iu0) * 0.25f * PI, iv0 + (v - iv0) * 0.25f * PI, col);
                }
            const uint32_t w = (uint32_t)cut[iu].size();
            for (uint32_t j = 0; j + 1 < (uint32_t)cut[iv].size(); ++j)
                for (uint32_t i = 0; i + 1 < w; ++i) {
                    const uint32_t c = base + j * w + i;
                    for (uint32_t k : { c, c + 1, c + w + 1, c, c + w + 1, c + w }) mesh->idx.push_back(k);
                }
        }
    }
}

void PanelPen::sweep(const std::vector<Vec3>& path0, const Vec3& side, const Poly& section, bool closed) {
    // Straight runs longer than a cell get points of their own.
    std::vector<Vec3> path;
    for (size_t i = 0; i < path0.size(); ++i) {
        path.push_back(path0[i]);
        if (i + 1 == path0.size()) break;
        const int n = (int)std::ceil(length(path0[i + 1] - path0[i]) / cell - 0.01f);
        for (int k = 1; k < n; ++k) path.push_back(lerp(path0[i], path0[i + 1], (float)k / n));
    }
    const size_t np = path.size(), ns = section.size();
    if (np < 2 || ns < 3) return;
    const Vec3 S = normalize(side);
    std::vector<P2> sn(ns);
    for (size_t k = 0; k < ns; ++k) {
        const P2 &a = section[(k + ns - 1) % ns], &b = section[k], &c = section[(k + 1) % ns];
        auto out = [](const P2& s, const P2& t) { const float l = std::max(std::sqrt(sq(t.u - s.u) + sq(t.v - s.v)), 1.0e-9f); return P2{ (t.v - s.v) / l, -(t.u - s.u) / l }; };
        const P2 n0 = out(a, b), n1 = out(b, c);
        sn[k] = { n0.u + n1.u, n0.v + n1.v };
    }
    std::vector<Vec3> N(np);
    float run = 0.0f;
    const uint32_t base = (uint32_t)mesh->verts.size(), row = (uint32_t)ns + 1;
    // Where it closes, round the section or along the path, there are two
    // vertices: the picture on it starts there and ends there.
    const size_t rings = closed ? np : np - 1;
    for (size_t r = 0; r <= rings; ++r) {
        const size_t i = r % np;
        const Vec3 &a = path[i ? i - 1 : (closed ? np - 1 : 0)], &b = path[i + 1 < np ? i + 1 : (closed ? 0 : np - 1)];
        N[i] = normalizeSafe(cross(b - a, S), Vec3(0, 1, 0));
        if (r) run += length(path[i] - path[r - 1]);
        float round = 0.0f;
        for (size_t j = 0; j <= ns; ++j) {
            const P2 &p = section[j % ns], &next = section[(j + 1) % ns];
            vert(path[i] + S * p.u + N[i] * p.v, S * sn[j % ns].u + N[i] * sn[j % ns].v, run, round, col);
            round += std::sqrt(sq(next.u - p.u) + sq(next.v - p.v));
        }
    }
    for (uint32_t i = 0; i < (uint32_t)rings; ++i)
        for (uint32_t k = 0; k < (uint32_t)ns; ++k) {
            const uint32_t a = base + i * row + k;
            for (uint32_t t : { a, a + 1, a + row + 1, a, a + row + 1, a + row }) mesh->idx.push_back(t);
        }
    if (closed) return;
    for (int end = 0; end < 2; ++end) {
        const size_t i = end ? np - 1 : 0;
        const Vec3 n = end ? path[i] - path[i - 1] : path[0] - path[1];
        const uint32_t cap = (uint32_t)mesh->verts.size();
        for (size_t k = 0; k < ns; ++k) vert(path[i] + S * section[k].u + N[i] * section[k].v, n, section[k].u, section[k].v, col);
        for (size_t k = 1; k + 1 < ns; ++k) for (uint32_t t : { cap, cap + (uint32_t)k, cap + (uint32_t)k + 1 }) mesh->idx.push_back(t);
    }
}

void PanelPen::tube(const Vec3& a, const Vec3& b, float ra, float rb, int sides) {
    const float len = length(b - a);
    if (len < 1.0e-6f) return;
    if (rb < 0.0f) rb = ra;
    PanelPen t = *this;
    t.o = o + rotate(q, a);
    t.q = normalize(q * fromTo(Vec3(1, 0, 0), (b - a) / len));
    std::vector<P2> p = { { 0, 0 }, { 0, ra } };
    const int n = std::max(1, (int)std::ceil(len / cell - 0.01f));
    for (int i = 1; i <= n; ++i) p.push_back({ len * (float)i / n, lerpf(ra, rb, (float)i / n) });
    p.push_back({ len, 0 });
    t.lathe(p, sides);
}

void PanelPen::lathe(const std::vector<P2>& p, int sides) {
    // Going along +u the outside of the profile is up: the side of larger radius.
    std::vector<P2> dirs;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        const float du = p[i + 1].u - p[i].u, dv = p[i + 1].v - p[i].v, l = std::max(std::sqrt(du * du + dv * dv), 1.0e-9f);
        dirs.push_back({ -dv / l, du / l });
    }
    float R = 0.0f, run = 0.0f;
    for (const P2& ring : p) R = std::max(R, ring.v);
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        // Smooth over a shallow angle, sharp over a corner.
        P2 n0 = dirs[i], n1 = dirs[i];
        if (i && dirs[i - 1].u * dirs[i].u + dirs[i - 1].v * dirs[i].v > 0.70f) n0 = { dirs[i].u + dirs[i - 1].u, dirs[i].v + dirs[i - 1].v };
        if (i + 2 < p.size() && dirs[i + 1].u * dirs[i].u + dirs[i + 1].v * dirs[i].v > 0.70f) n1 = { dirs[i].u + dirs[i + 1].u, dirs[i].v + dirs[i + 1].v };
        const uint32_t base = (uint32_t)mesh->verts.size();
        // A picture is wrapped round what is a barrel and laid flat on what is a disc.
        const bool disc = std::fabs(p[i + 1].v - p[i].v) > 1.5f * std::fabs(p[i + 1].u - p[i].u);
        const float next = run + std::sqrt(sq(p[i + 1].u - p[i].u) + sq(p[i + 1].v - p[i].v));
        for (int k = 0; k <= sides; ++k) {
            const float a = TWO_PI * (float)k / (float)sides, c = std::cos(a), s = std::sin(a);
            for (int e = 0; e < 2; ++e) {
                const P2 &x = p[i + (size_t)e], &n = e ? n1 : n0;
                vert(Vec3(x.u, x.v * c, x.v * s), Vec3(n.u, n.v * c, n.v * s), disc ? x.v * s : a * R, disc ? x.v * c : (e ? next : run), col);
            }
        }
        run = next;
        for (int k = 0; k < sides; ++k) {
            const uint32_t a = base + (uint32_t)k * 2;
            if (p[i].v > 1.0e-6f) for (uint32_t t : { a, a + 1, a + 2 }) mesh->idx.push_back(t);
            if (p[i + 1].v > 1.0e-6f) for (uint32_t t : { a + 2, a + 1, a + 3 }) mesh->idx.push_back(t);
        }
    }
}

// -------------------------------------------------------------- pictures ---
void uvTangents(SimpleMeshData& m) {
    std::vector<Vec3> tu(m.verts.size()), tv(m.verts.size());
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
        const SimpleVertex &a = m.verts[m.idx[t]], &b = m.verts[m.idx[t + 1]], &c = m.verts[m.idx[t + 2]];
        const Vec3 e = b.pos - a.pos, f = c.pos - a.pos;
        const float ue = b.uv[0] - a.uv[0], ve = b.uv[1] - a.uv[1], uf = c.uv[0] - a.uv[0], vf = c.uv[1] - a.uv[1], det = ue * vf - uf * ve;
        if (std::fabs(det) < 1.0e-12f) continue;
        // Weighed by its area: the direction is what counts, not the scale.
        const float w = length(cross(e, f));
        const Vec3 u = normalizeSafe((e * vf - f * ve) * (det < 0.0f ? -1.0f : 1.0f), Vec3()) * w, v = normalizeSafe((f * ue - e * uf) * (det < 0.0f ? -1.0f : 1.0f), Vec3()) * w;
        for (int k = 0; k < 3; ++k) { tu[m.idx[t + (size_t)k]] += u; tv[m.idx[t + (size_t)k]] += v; }
    }
    for (size_t i = 0; i < m.verts.size(); ++i) {
        SimpleVertex& s = m.verts[i];
        const Vec3 any = normalizeSafe(cross(std::fabs(s.nrm.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(0, 0, 1), s.nrm), Vec3(1, 0, 0));
        const Vec3 t = normalizeSafe(tu[i] - s.nrm * dot(s.nrm, tu[i]), any);
        s.tan[0] = (int8_t)std::lround(t.x * 127.0f); s.tan[1] = (int8_t)std::lround(t.y * 127.0f); s.tan[2] = (int8_t)std::lround(t.z * 127.0f);
        s.tan[3] = dot(cross(s.nrm, t), tv[i]) < 0.0f ? -127 : 127;
    }
}

void refineMesh(SimpleMeshData& m, float longest, std::vector<float>* rough, float over) {
    for (int pass = 0; pass < 10 && m.idx.size() < 600000; ++pass) {
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> half;
        std::vector<uint32_t> out;
        out.reserve(m.idx.size() * 2);
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
            const uint32_t v[3] = { m.idx[t], m.idx[t + 1], m.idx[t + 2] };
            uint32_t mid[3];
            int cut = 0;
            for (int e = 0; e < 3; ++e) {
                const uint32_t a = v[e], b = v[(e + 1) % 3];
                mid[e] = UINT32_MAX;
                if (length(m.verts[b].pos - m.verts[a].pos) <= longest || (rough && std::max((*rough)[a], (*rough)[b]) < over)) continue;
                const auto at = half.emplace(std::minmax(a, b), (uint32_t)m.verts.size());
                if (at.second) {
                    SimpleVertex x = m.verts[a];
                    const SimpleVertex& y = m.verts[b];
                    x.pos = (x.pos + y.pos) * 0.5f;
                    x.nrm = normalizeSafe(x.nrm + y.nrm, x.nrm);
                    x.col = (x.col + y.col) * 0.5f;
                    x.uv[0] = 0.5f * (x.uv[0] + y.uv[0]); x.uv[1] = 0.5f * (x.uv[1] + y.uv[1]);
                    m.verts.push_back(x);
                    if (rough) { const float r = 0.5f * ((*rough)[a] + (*rough)[b]); rough->push_back(r); }
                }
                mid[e] = at.first->second;
                ++cut;
            }
            auto tri = [&](uint32_t a, uint32_t b, uint32_t c) { out.push_back(a); out.push_back(b); out.push_back(c); };
            if (cut == 0) { tri(v[0], v[1], v[2]); continue; }
            if (cut == 3) { tri(v[0], mid[0], mid[2]); tri(mid[0], v[1], mid[1]); tri(mid[2], mid[1], v[2]); tri(mid[0], mid[1], mid[2]); continue; }
            // Turned so that the first edge is cut, and with two the last is not.
            int r = 0;
            while (mid[r] == UINT32_MAX || (cut == 2 && mid[(r + 1) % 3] == UINT32_MAX)) ++r;
            const uint32_t a = v[r], b = v[(r + 1) % 3], c = v[(r + 2) % 3], ab = mid[r], bc = mid[(r + 1) % 3];
            if (cut == 1) { tri(a, ab, c); tri(ab, b, c); }
            else { tri(ab, b, bc); tri(a, ab, bc); tri(a, bc, c); }
        }
        const bool done = out.size() == m.idx.size();
        m.idx.swap(out);
        if (done) return;
    }
}

// --------------------------------------------------------- broken glass ---
SimpleMeshData crackPane(const SimpleMeshData& pane, const Vec3& at, uint32_t seed) {
    SimpleMeshData out;
    auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
    // The outer face is the one the biggest triangle is on, or its twin
    // behind: the one further out along itself.
    Vec3 n, mid;
    float most = 0.0f;
    for (size_t t = 0; t + 2 < pane.idx.size(); t += 3) {
        const Vec3 &a = pane.verts[pane.idx[t]].pos, &b = pane.verts[pane.idx[t + 1]].pos, &c = pane.verts[pane.idx[t + 2]].pos, g = cross(b - a, c - a);
        if (length(g) > most) { most = length(g); n = g / most; mid = a; }
    }
    if (most <= 0.0f) return out;
    // Out of the vehicle, whose middle is the origin.
    if (dot(n, mid) < 0.0f) n = n * -1.0f;
    const Vec3 v = normalizeSafe(Vec3(0, 1, 0) - n * n.y, Vec3(0, 0, 1)), u = cross(v, n);
    auto flat = [&](const Vec3& p) { return P2{ dot(p, u), dot(p, v) }; };
    // Struck where the pane is, not past its edge.
    std::vector<uint32_t> face;
    P2 lo{ 1.0e9f, 1.0e9f }, hi{ -1.0e9f, -1.0e9f }, hit{};
    float nearest = 1.0e9f;
    for (size_t t = 0; t + 2 < pane.idx.size(); t += 3) {
        const SimpleVertex *x[3] = { &pane.verts[pane.idx[t]], &pane.verts[pane.idx[t + 1]], &pane.verts[pane.idx[t + 2]] };
        if (dot(x[0]->nrm + x[1]->nrm + x[2]->nrm, n) < 1.5f) continue;
        face.push_back((uint32_t)t);
        const Vec3 c = (x[0]->pos + x[1]->pos + x[2]->pos) / 3.0f;
        if (length(c - at) < nearest) { nearest = length(c - at); hit = flat(c); }
        for (const SimpleVertex* q : x) { const P2 p = flat(q->pos); lo = { std::min(lo.u, p.u), std::min(lo.v, p.v) }; hi = { std::max(hi.u, p.u), std::max(hi.v, p.v) }; }
    }
    if (face.empty()) return out;
    const float reach = std::sqrt(sq(std::max(hit.u - lo.u, hi.u - hit.u)) + sq(std::max(hit.v - lo.v, hi.v - hit.v)));
    // Rays that wander a little, their points on circles further and further
    // apart; between neighbours a ring's piece, whole near the middle and
    // fewer and fewer further out.
    const int rays = 13 + (int)(5.0f * rnd());
    std::vector<float> r = { 0.012f };
    while (r.back() < reach) r.push_back(r.back() * 1.45f + 0.012f);
    std::vector<std::vector<P2>> ray((size_t)rays);
    for (int k = 0; k < rays; ++k) {
        float a = TWO_PI * ((float)k + 0.7f * (rnd() - 0.5f)) / (float)rays;
        const float end = rnd() < 0.35f ? reach * (0.35f + 0.4f * rnd()) : reach;
        for (float d : r) {
            if (d > end) break;
            ray[(size_t)k].push_back({ hit.u + d * std::cos(a), hit.v + d * std::sin(a) });
            a += 0.16f * (rnd() - 0.5f);
        }
    }
    std::vector<Poly> strips;
    auto strip = [&](const P2& a, const P2& b, float wa, float wb) {
        const float du = b.u - a.u, dv = b.v - a.v, l = std::sqrt(du * du + dv * dv);
        if (l < 1.0e-5f) return;
        const P2 s{ -dv / l, du / l };
        strips.push_back({ { a.u - s.u * wa, a.v - s.v * wa }, { b.u - s.u * wb, b.v - s.v * wb }, { b.u + s.u * wb, b.v + s.v * wb }, { a.u + s.u * wa, a.v + s.v * wa } });
    };
    for (int k = 0; k < rays; ++k) {
        const std::vector<P2>&a = ray[(size_t)k], &b = ray[(size_t)((k + 1) % rays)];
        for (size_t i = 0; i < a.size(); ++i) {
            const float w = 0.0009f + 0.0012f * std::exp(-r[i] / 0.15f);
            if (i + 1 < a.size()) strip(a[i], a[i + 1], w, 0.0009f + 0.0012f * std::exp(-r[i + 1] / 0.15f));
            if (i < b.size() && rnd() < std::exp(-r[i] / 0.35f)) strip(a[i], b[i], 0.8f * w, 0.8f * w);
        }
    }
    // Crushed white where it was hit.
    strips.push_back(roundPoly(hit.u, hit.v, 0.016f, 7));
    for (uint32_t t : face) {
        const SimpleVertex *x[3] = { &pane.verts[pane.idx[t]], &pane.verts[pane.idx[t + 1]], &pane.verts[pane.idx[t + 2]] };
        Poly tri = { flat(x[0]->pos), flat(x[1]->pos), flat(x[2]->pos) };
        const float area = polyArea(tri);
        if (std::fabs(area) < 1.0e-8f) continue;
        const P2 o = tri[0], e = { tri[1].u - o.u, tri[1].v - o.v }, f = { tri[2].u - o.u, tri[2].v - o.v };
        const float det = e.u * f.v - e.v * f.u;
        if (area < 0.0f) std::swap(tri[1], tri[2]);
        for (const Poly& s : strips) {
            const Poly cut = clipPoly(s, tri);
            if (cut.size() < 3 || polyArea(cut) < 1.0e-8f) continue;
            const uint32_t base = (uint32_t)out.verts.size();
            for (const P2& p : cut) {
                const float b = ((p.u - o.u) * f.v - (p.v - o.v) * f.u) / det, c = (e.u * (p.v - o.v) - e.v * (p.u - o.u)) / det;
                SimpleVertex q = *x[0];
                q.nrm = normalizeSafe(x[0]->nrm * (1.0f - b - c) + x[1]->nrm * b + x[2]->nrm * c, n);
                q.pos = x[0]->pos * (1.0f - b - c) + x[1]->pos * b + x[2]->pos * c + q.nrm * 0.0015f;
                q.col = Vec3(0.62f, 0.67f, 0.68f);
                q.uv[0] = p.u; q.uv[1] = -p.v;
                out.verts.push_back(q);
            }
            for (uint32_t k = 1; k + 1 < (uint32_t)cut.size(); ++k) for (uint32_t i : { base, base + k, base + k + 1 }) out.idx.push_back(i);
        }
    }
    uvTangents(out);
    return out;
}

} // namespace pm
