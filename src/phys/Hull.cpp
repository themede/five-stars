// =============================================================================
//  Hull.cpp - building convex hulls, and bodies from lists of shapes.
//
//  The hull is grown one corner at a time, always the point that sticks out
//  farthest: the faces that see it are taken away and the hole is closed with
//  a fan to it. In doubles, because half the faces of anything man made are
//  exactly flat, and "is this point above that plane" is then a question about
//  the last few bits. Triangles in one plane are joined into one face at the
//  end: a crate's side has to be one face with four corners, or its contact
//  patch would be cut along a diagonal nobody drew.
// =============================================================================
#include "Hull.h"
#include "Collide.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

// A triangle while the hull grows. adj[k] is across the edge v[k] -> v[k + 1].
struct Tri {
    int v[3], adj[3];
    Vec3d n;
    double d = 0;
    bool alive = true;
    void plane(const std::vector<Vec3d>& p) {
        n = cross(p[(size_t)v[1]] - p[(size_t)v[0]], p[(size_t)v[2]] - p[(size_t)v[0]]);
        const double l = length(n);
        n = l > 0 ? n * (1.0 / l) : Vec3d(0, 0, 0);
        d = dot(n, p[(size_t)v[0]]);
    }
    double above(const Vec3d& q) const { return dot(n, q) - d; }
};

struct Grower {
    std::vector<Vec3d> p;
    std::vector<Tri> t;
    double tol = 0;             // nothing this close to a plane is off it

    bool start() {
        const int n = (int)p.size();
        // The two extremes farthest apart, the point farthest off their line,
        // the point farthest off that plane.
        int ex[6] = { 0, 0, 0, 0, 0, 0 };
        for (int i = 1; i < n; ++i) {
            const Vec3d& q = p[(size_t)i];
            if (q.x < p[(size_t)ex[0]].x) ex[0] = i;
            if (q.x > p[(size_t)ex[1]].x) ex[1] = i;
            if (q.y < p[(size_t)ex[2]].y) ex[2] = i;
            if (q.y > p[(size_t)ex[3]].y) ex[3] = i;
            if (q.z < p[(size_t)ex[4]].z) ex[4] = i;
            if (q.z > p[(size_t)ex[5]].z) ex[5] = i;
        }
        int a = 0, b = 0;
        double best = 0;
        for (int i = 0; i < 6; ++i)
            for (int j = i + 1; j < 6; ++j) {
                const double l = length(p[(size_t)ex[i]] - p[(size_t)ex[j]]);
                if (l > best) { best = l; a = ex[i]; b = ex[j]; }
            }
        if (best <= tol) return false;
        const Vec3d ab = (p[(size_t)b] - p[(size_t)a]) * (1.0 / best);
        int c = -1;
        best = tol;
        for (int i = 0; i < n; ++i) {
            const double l = length(cross(p[(size_t)i] - p[(size_t)a], ab));
            if (l > best) { best = l; c = i; }
        }
        if (c < 0) return false;
        Vec3d nn = cross(p[(size_t)b] - p[(size_t)a], p[(size_t)c] - p[(size_t)a]);
        nn = nn * (1.0 / length(nn));
        int d = -1;
        best = tol;
        for (int i = 0; i < n; ++i) {
            const double l = std::fabs(dot(p[(size_t)i] - p[(size_t)a], nn));
            if (l > best) { best = l; d = i; }
        }
        if (d < 0) return false;
        if (dot(p[(size_t)d] - p[(size_t)a], nn) > 0) std::swap(b, c);    // d is below a b c
        const int f[4][3] = { { a, b, c }, { a, d, b }, { b, d, c }, { c, d, a } };
        const int g[4][3] = { { 1, 2, 3 }, { 3, 2, 0 }, { 1, 3, 0 }, { 2, 1, 0 } };
        t.clear();
        for (int k = 0; k < 4; ++k) {
            Tri q;
            for (int e = 0; e < 3; ++e) { q.v[e] = f[k][e]; q.adj[e] = g[k][e]; }
            q.plane(p);
            t.push_back(q);
        }
        return true;
    }

    int corners() const {
        std::vector<char> on(p.size(), 0);
        int c = 0;
        for (const Tri& q : t)
            if (q.alive) for (int v : q.v) if (!on[(size_t)v]) { on[(size_t)v] = 1; ++c; }
        return c;
    }

    // Takes in point i, seen by face f. False (and nothing changed) if the
    // hole it would leave is not one plain loop.
    bool add(int i, int f) {
        const Vec3d& q = p[(size_t)i];
        // Faces the point is in the plane of go too, or the fan would lay a
        // sliver along them.
        std::vector<int> seen{ f }, stack{ f };
        std::vector<char> vis(t.size(), 0);
        vis[(size_t)f] = 1;
        while (!stack.empty()) {
            const int k = stack.back();
            stack.pop_back();
            for (int a : t[(size_t)k].adj)
                if (!vis[(size_t)a] && t[(size_t)a].above(q) > -tol * 0.1) {
                    vis[(size_t)a] = 1;
                    seen.push_back(a);
                    stack.push_back(a);
                }
        }
        struct Rim { int a, b, out; };
        std::vector<Rim> rim;
        for (int k : seen)
            for (int e = 0; e < 3; ++e) {
                const int o = t[(size_t)k].adj[e];
                if (!vis[(size_t)o]) rim.push_back({ t[(size_t)k].v[e], t[(size_t)k].v[(e + 1) % 3], o });
            }
        if (rim.size() < 3) return false;
        // In order round the hole.
        for (size_t k = 0; k + 1 < rim.size(); ++k) {
            size_t j = k + 1;
            while (j < rim.size() && rim[j].a != rim[k].b) ++j;
            if (j == rim.size()) return false;
            std::swap(rim[k + 1], rim[j]);
        }
        if (rim.back().b != rim.front().a) return false;
        const int base = (int)t.size(), m = (int)rim.size();
        for (int k = 0; k < m; ++k) {
            Tri nw;
            nw.v[0] = rim[(size_t)k].a; nw.v[1] = rim[(size_t)k].b; nw.v[2] = i;
            nw.adj[0] = rim[(size_t)k].out;
            nw.adj[1] = base + (k + 1) % m;
            nw.adj[2] = base + (k + m - 1) % m;
            nw.plane(p);
            if (dot(nw.n, nw.n) < 0.5) { t.resize((size_t)base); return false; }
            t.push_back(nw);
        }
        for (int k = 0; k < m; ++k) {
            Tri& o = t[(size_t)rim[(size_t)k].out];
            for (int e = 0; e < 3; ++e)
                if (o.v[e] == rim[(size_t)k].b && o.v[(e + 1) % 3] == rim[(size_t)k].a) o.adj[e] = base + k;
        }
        for (int k : seen) t[(size_t)k].alive = false;
        return true;
    }

    void grow(int maxVerts) {
        std::vector<char> done(p.size(), 0);
        for (const Tri& q : t) for (int v : q.v) done[(size_t)v] = 1;
        for (int round = 0; round < (int)p.size() + 8; ++round) {
            if (corners() >= maxVerts) return;
            int bi = -1, bf = -1;
            double best = tol;
            for (int i = 0; i < (int)p.size(); ++i) {
                if (done[(size_t)i]) continue;
                double far = -1e30;
                int ff = -1;
                for (int f = 0; f < (int)t.size(); ++f) {
                    if (!t[(size_t)f].alive) continue;
                    const double h = t[(size_t)f].above(p[(size_t)i]);
                    if (h > far) { far = h; ff = f; }
                }
                if (far <= tol) { done[(size_t)i] = 1; continue; }    // inside, and the hull only grows
                if (far > best) { best = far; bi = i; bf = ff; }
            }
            if (bi < 0) return;
            add(bi, bf);
            done[(size_t)bi] = 1;
        }
    }

    // Triangles into flat faces: from the biggest outwards, whatever lies in
    // its plane. Returns the face of each triangle and how many there are.
    int join(std::vector<int>& face, double flat) const {
        face.assign(t.size(), -1);
        std::vector<std::pair<double, int>> bySize;
        for (int k = 0; k < (int)t.size(); ++k) {
            if (!t[(size_t)k].alive) continue;
            const int* v = t[(size_t)k].v;
            const double a = length(cross(p[(size_t)v[1]] - p[(size_t)v[0]], p[(size_t)v[2]] - p[(size_t)v[0]]));
            bySize.push_back({ -a, k });
        }
        std::sort(bySize.begin(), bySize.end());
        int n = 0;
        std::vector<int> stack;
        for (const auto& s : bySize) {
            if (face[(size_t)s.second] >= 0) continue;
            const Tri& seed = t[(size_t)s.second];
            face[(size_t)s.second] = n;
            stack.assign(1, s.second);
            while (!stack.empty() && flat > 0) {
                const int k = stack.back();
                stack.pop_back();
                for (int a : t[(size_t)k].adj) {
                    if (face[(size_t)a] >= 0) continue;
                    const Tri& o = t[(size_t)a];
                    if (dot(o.n, seed.n) < 0.98) continue;
                    if (std::fabs(seed.above(p[(size_t)o.v[0]])) > flat || std::fabs(seed.above(p[(size_t)o.v[1]])) > flat ||
                        std::fabs(seed.above(p[(size_t)o.v[2]])) > flat) continue;
                    face[(size_t)a] = n;
                    stack.push_back(a);
                }
            }
            ++n;
        }
        return n;
    }

    // The loops round n faces, corners between only two faces left out.
    bool loops(const std::vector<int>& face, int n, std::vector<std::vector<int>>& out) const {
        out.assign((size_t)n, {});
        std::vector<std::vector<std::pair<int, int>>> rim((size_t)n);
        for (int k = 0; k < (int)t.size(); ++k) {
            if (!t[(size_t)k].alive) continue;
            for (int e = 0; e < 3; ++e)
                if (face[(size_t)t[(size_t)k].adj[e]] != face[(size_t)k])
                    rim[(size_t)face[(size_t)k]].push_back({ t[(size_t)k].v[e], t[(size_t)k].v[(e + 1) % 3] });
        }
        std::vector<int> uses(p.size(), 0);
        for (int f = 0; f < n; ++f) {
            auto& r = rim[(size_t)f];
            for (size_t k = 0; k + 1 < r.size(); ++k) {
                size_t j = k + 1;
                while (j < r.size() && r[j].first != r[k].second) ++j;
                if (j == r.size()) return false;
                std::swap(r[k + 1], r[j]);
            }
            if (r.size() < 3 || r.back().second != r.front().first) return false;
            for (const auto& e : r) ++uses[(size_t)e.first];
        }
        for (int f = 0; f < n; ++f) {
            for (const auto& e : rim[(size_t)f]) if (uses[(size_t)e.first] >= 3) out[(size_t)f].push_back(e.first);
            if (out[(size_t)f].size() < 3) return false;
        }
        return true;
    }
};

} // namespace

bool buildHull(const Vec3* pts, int n, Hull& out, int maxVerts) {
    out = Hull();
    if (n < 4) return false;
    maxVerts = std::max(4, std::min(maxVerts, Hull::kMaxVerts));
    Vec3 lo = pts[0], hi = pts[0];
    float far = 0.0f;
    for (int i = 0; i < n; ++i) {
        lo = minV(lo, pts[i]);
        hi = maxV(hi, pts[i]);
        far = std::max(far, std::max(std::fabs(pts[i].x), std::max(std::fabs(pts[i].y), std::fabs(pts[i].z))));
    }
    const Vec3d mid = (Vec3d(lo) + Vec3d(hi)) * 0.5;
    const double size = length(Vec3d(hi) - Vec3d(lo));
    Grower g;
    // As flat as a float that far out can say, and a hair of its size.
    g.tol = std::max(size * 2.0e-5, (double)far * 2.0e-7);
    g.p.reserve((size_t)n);
    for (int i = 0; i < n; ++i) {
        const Vec3d q = Vec3d(pts[i]) - mid;
        bool twin = false;
        for (const Vec3d& o : g.p) if (length(o - q) <= g.tol) { twin = true; break; }
        if (!twin) g.p.push_back(q);
    }
    if (g.p.size() < 4 || !g.start()) return false;
    g.grow(maxVerts);

    std::vector<int> face;
    std::vector<std::vector<int>> rings;
    int nf = g.join(face, g.tol * 4.0);
    if (!g.loops(face, nf, rings)) {
        nf = g.join(face, 0.0);                     // slivers met badly: leave it in triangles
        if (!g.loops(face, nf, rings)) return false;
    }

    // Volume, centre and second moments, by tetrahedra to the middle.
    double vol = 0, c[3] = { 0, 0, 0 }, m[6] = { 0, 0, 0, 0, 0, 0 };
    for (const auto& r : rings)
        for (size_t k = 1; k + 1 < r.size(); ++k) {
            const Vec3d &a = g.p[(size_t)r[0]], &b = g.p[(size_t)r[k]], &e = g.p[(size_t)r[k + 1]];
            const double v = dot(a, cross(b, e)) / 6.0;
            const Vec3d s = a + b + e;
            vol += v;
            c[0] += v * s.x * 0.25; c[1] += v * s.y * 0.25; c[2] += v * s.z * 0.25;
            const double w = v / 20.0;
            m[0] += w * (a.x * a.x + b.x * b.x + e.x * e.x + s.x * s.x);
            m[1] += w * (a.y * a.y + b.y * b.y + e.y * e.y + s.y * s.y);
            m[2] += w * (a.z * a.z + b.z * b.z + e.z * e.z + s.z * s.z);
            m[3] += w * (a.x * a.y + b.x * b.y + e.x * e.y + s.x * s.y);
            m[4] += w * (a.x * a.z + b.x * b.z + e.x * e.z + s.x * s.z);
            m[5] += w * (a.y * a.z + b.y * b.z + e.y * e.z + s.y * s.z);
        }
    if (vol <= 0) return false;
    const Vec3d com(c[0] / vol, c[1] / vol, c[2] / vol);
    out.com = (mid + com).f();
    out.volume = (float)vol;
    out.cov[0] = (float)(m[0] / vol - com.x * com.x);
    out.cov[1] = (float)(m[1] / vol - com.y * com.y);
    out.cov[2] = (float)(m[2] / vol - com.z * com.z);
    out.cov[3] = (float)(m[3] / vol - com.x * com.y);
    out.cov[4] = (float)(m[4] / vol - com.x * com.z);
    out.cov[5] = (float)(m[5] / vol - com.y * com.z);

    std::vector<int> index(g.p.size(), -1);
    for (const auto& r : rings) {
        Hull::Face f;
        f.first = (uint16_t)out.loop.size();
        f.count = (uint16_t)r.size();
        Vec3d nn;
        for (size_t k = 0; k < r.size(); ++k) {
            const int v = r[k];
            if (index[(size_t)v] < 0) {
                index[(size_t)v] = (int)out.verts.size();
                out.verts.push_back((g.p[(size_t)v] - com).f());
            }
            out.loop.push_back((uint8_t)index[(size_t)v]);
            nn = nn + cross(g.p[(size_t)v], g.p[(size_t)r[(k + 1) % r.size()]]);
        }
        nn = nn * (1.0 / length(nn));
        double d = -1e30;
        for (int v : r) d = std::max(d, dot(nn, g.p[(size_t)v] - com));
        f.n = nn.f();
        f.d = (float)d;
        out.faces.push_back(f);
    }
    for (int f = 0; f < (int)out.faces.size(); ++f) {
        const Hull::Face& F = out.faces[(size_t)f];
        for (int k = 0; k < F.count; ++k) {
            const uint8_t a = out.loop[(size_t)(F.first + k)], b = out.loop[(size_t)(F.first + (k + 1) % F.count)];
            if (a > b) continue;                    // the face across has it the other way round
            int other = -1;
            for (int h = 0; h < (int)out.faces.size() && other < 0; ++h) {
                const Hull::Face& G = out.faces[(size_t)h];
                for (int j = 0; j < G.count; ++j)
                    if (out.loop[(size_t)(G.first + j)] == b && out.loop[(size_t)(G.first + (j + 1) % G.count)] == a) other = h;
            }
            if (other < 0) { out = Hull(); return false; }
            Hull::Edge e;
            e.a = a; e.b = b; e.f0 = (uint8_t)f; e.f1 = (uint8_t)other;
            out.edges.push_back(e);
        }
    }
    out.lo = Vec3(1e30f);
    out.hi = Vec3(-1e30f);
    for (const Vec3& v : out.verts) {
        out.lo = minV(out.lo, v);
        out.hi = maxV(out.hi, v);
        out.radius = std::max(out.radius, length(v));
    }
    out.thin = 1e30f;
    for (const Hull::Face& f : out.faces) {
        float low = 1e30f;
        for (const Vec3& v : out.verts) low = std::min(low, dot(f.n, v));
        out.thin = std::min(out.thin, 0.5f * (f.d - low));
    }
    for (size_t i = 0; i < out.verts.size(); ++i) { out.vs[0][i] = out.verts[i].x; out.vs[1][i] = out.verts[i].y; out.vs[2][i] = out.verts[i].z; }
    for (size_t i = 0; i < out.faces.size(); ++i) { out.ns[0][i] = out.faces[i].n.x; out.ns[1][i] = out.faces[i].n.y; out.ns[2][i] = out.faces[i].n.z; }
    return true;
}

std::shared_ptr<const Hull> makeHull(const std::vector<Vec3>& pts) {
    auto h = std::make_shared<Hull>();
    if (!buildHull(pts.data(), (int)pts.size(), *h)) return nullptr;
    return h;
}

// ------------------------------------------------------------ inertia ---
void principalAxes(const float in[6], Vec3& moments, Quat& axes) {
    double a[3][3] = { { in[0], in[3], in[4] }, { in[3], in[1], in[5] }, { in[4], in[5], in[2] } };
    double v[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };      // columns: the axes
    const double small = 1.0e-6 * (std::fabs(a[0][0]) + std::fabs(a[1][1]) + std::fabs(a[2][2]));
    // Jacobi: turn the biggest off-diagonal entry away, by the smaller angle,
    // so the axes stay as near the ones given as they can.
    for (int it = 0; it < 24; ++it) {
        int p = 0, q = 1;
        if (std::fabs(a[0][2]) > std::fabs(a[p][q])) { p = 0; q = 2; }
        if (std::fabs(a[1][2]) > std::fabs(a[p][q])) { p = 1; q = 2; }
        if (std::fabs(a[p][q]) <= small) break;
        const double th = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
        const double t = (th >= 0 ? 1.0 : -1.0) / (std::fabs(th) + std::sqrt(th * th + 1.0));
        const double c = 1.0 / std::sqrt(t * t + 1.0), s = t * c;
        for (int k = 0; k < 3; ++k) {
            const double x = a[k][p], y = a[k][q];
            a[k][p] = c * x - s * y;
            a[k][q] = s * x + c * y;
        }
        for (int k = 0; k < 3; ++k) {
            const double x = a[p][k], y = a[q][k];
            a[p][k] = c * x - s * y;
            a[q][k] = s * x + c * y;
        }
        for (int k = 0; k < 3; ++k) {
            const double x = v[k][p], y = v[k][q];
            v[k][p] = c * x - s * y;
            v[k][q] = s * x + c * y;
        }
    }
    moments = Vec3((float)a[0][0], (float)a[1][1], (float)a[2][2]);
    axes = quatFromBasis(Vec3((float)v[0][0], (float)v[1][0], (float)v[2][0]), Vec3((float)v[0][1], (float)v[1][1], (float)v[2][1]),
                         Vec3((float)v[0][2], (float)v[1][2], (float)v[2][2]));
}

// ------------------------------------------------- a body from shapes ---
namespace {

// A shape on its way into a body: where its centre of mass is, which way its
// axes point (model axes), its volume and its second moments per unit mass in
// its own axes.
struct Part {
    RigidShape s;
    float volume = 0.0f, mass = 0.0f, thin = 0.0f;
    float cov[6] = { 0, 0, 0, 0, 0, 0 };
};

bool measure(const ShapeIn& in, Part& p) {
    const PropShape& f = *in.shape;
    RigidShape& s = p.s;
    s.material = (uint8_t)in.material;
    s.piece = (int16_t)in.piece;
    s.c = f.c;
    s.q = normalize(f.q);
    s.half = f.half;
    s.radius = f.radius;
    RigidBody simple;                       // for the volume and moments the plain shapes already have
    simple.half = f.half;
    simple.radius = f.radius;
    switch (f.kind) {
    case PropShapeKind::Sphere:
        s.kind = simple.shape = RigidShapeKind::Sphere;
        s.half = Vec3();
        s.reach = p.thin = f.radius;
        break;
    case PropShapeKind::Capsule:
        s.kind = simple.shape = RigidShapeKind::Capsule;
        s.half = Vec3(0.0f, f.half.y, 0.0f);
        s.reach = f.half.y + f.radius;
        p.thin = f.radius;
        break;
    case PropShapeKind::Box:
        s.kind = simple.shape = RigidShapeKind::Box;
        s.radius = 0.0f;
        s.reach = length(f.half);
        p.thin = std::min(f.half.x, std::min(f.half.y, f.half.z));
        break;
    case PropShapeKind::Hull: {
        auto h = makeHull(f.points);
        if (!h) return false;
        s.kind = RigidShapeKind::Hull;
        s.c = f.c + rotate(s.q, h->com);
        s.half = maxV(-h->lo, h->hi);
        s.radius = 0.0f;
        s.reach = h->radius;
        p.thin = h->thin;
        p.volume = h->volume;
        for (int k = 0; k < 6; ++k) p.cov[k] = h->cov[k];
        s.hull = h;
        break;
    }
    }
    if (s.kind != RigidShapeKind::Hull) {
        p.volume = rigidVolume(simple);
        if (p.volume <= 0.0f) return false;
        rigidSetMass(simple, 1000.0f);      // big, clear of rigidSetMass's floor on tiny inertias
        const Vec3 I(1.0e-3f / simple.invI.x, 1.0e-3f / simple.invI.y, 1.0e-3f / simple.invI.z);
        p.cov[0] = 0.5f * (I.y + I.z - I.x);
        p.cov[1] = 0.5f * (I.x + I.z - I.y);
        p.cov[2] = 0.5f * (I.x + I.y - I.z);
    }
    p.mass = in.mass > 0.0f ? in.mass : p.volume * physMaterial(in.material).density;
    return p.volume > 0.0f && p.mass > 0.0f;
}

// R C R^T for a symmetric C (xx yy zz xy xz yz).
void turned(const Quat& q, const float c[6], double out[6]) {
    const Vec3 e[3] = { rotate(q, Vec3(1, 0, 0)), rotate(q, Vec3(0, 1, 0)), rotate(q, Vec3(0, 0, 1)) };
    const double C[3][3] = { { c[0], c[3], c[4] }, { c[3], c[1], c[5] }, { c[4], c[5], c[2] } };
    double r[3][3], o[3][3] = {};
    for (int k = 0; k < 3; ++k) { r[0][k] = e[k].x; r[1][k] = e[k].y; r[2][k] = e[k].z; }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int a = 0; a < 3; ++a)
                for (int b = 0; b < 3; ++b) o[i][j] += r[i][a] * C[a][b] * r[j][b];
    out[0] = o[0][0]; out[1] = o[1][1]; out[2] = o[2][2];
    out[3] = o[0][1]; out[4] = o[0][2]; out[5] = o[1][2];
}

bool assemble(std::vector<Part>& parts, const Vec3& pos, const Quat& rot, RigidBody& out) {
    out = RigidBody();
    double M = 0;
    Vec3d com;
    int heaviest = 0;
    for (size_t i = 0; i < parts.size(); ++i) {
        M += parts[i].mass;
        com = com + Vec3d(parts[i].s.c) * parts[i].mass;
        if (parts[i].mass > parts[(size_t)heaviest].mass) heaviest = (int)i;
    }
    if (parts.empty() || M <= 0) { out.alive = false; out.invMass = 0.0f; return false; }
    com = com * (1.0 / M);
    out.material = parts[(size_t)heaviest].s.material;
    if (out.material) {
        const PhysMaterial& m = physMaterial(out.material);
        out.friction = m.friction;
        out.restitution = m.restitution;
        out.rolling = m.rolling;
    }
    const RigidShape& one = parts[0].s;
    if (parts.size() == 1 && one.kind != RigidShapeKind::Hull) {
        out.shape = one.kind;
        out.half = one.half;
        out.radius = one.radius;
        out.piece = one.piece;
        out.modelQ = conjugate(one.q);
        out.modelAt = -rotate(out.modelQ, one.c);
        rigidSetMass(out, (float)M);
        if (one.kind == RigidShapeKind::Box) {
            // Without the floor rigidSetMass keeps for bodies set up by hand:
            // under it a centimetre cube turns a hundred times too slowly.
            const Vec3 h2(one.half.x * one.half.x, one.half.y * one.half.y, one.half.z * one.half.z);
            const float k = 3.0f / (float)M;
            out.invI = Vec3(std::min(1.0e9f, k / (h2.y + h2.z)), std::min(1.0e9f, k / (h2.x + h2.z)), std::min(1.0e9f, k / (h2.x + h2.y)));
        }
        out.placeModel(pos, rot);
        return true;
    }
    // Second moments of the lot about its centre; the inertia tensor is their
    // trace on the diagonal less the moments themselves.
    double C[6] = { 0, 0, 0, 0, 0, 0 };
    for (const Part& p : parts) {
        double c[6];
        turned(p.s.q, p.cov, c);
        const Vec3d d = Vec3d(p.s.c) - com;
        const double off[6] = { d.x * d.x, d.y * d.y, d.z * d.z, d.x * d.y, d.x * d.z, d.y * d.z };
        for (int k = 0; k < 6; ++k) C[k] += p.mass / M * (c[k] + off[k]);
    }
    const double tr = C[0] + C[1] + C[2];
    const float I[6] = { (float)(tr - C[0]), (float)(tr - C[1]), (float)(tr - C[2]), (float)-C[3], (float)-C[4], (float)-C[5] };
    auto sh = std::make_shared<RigidShapes>();
    Quat axes;
    principalAxes(I, sh->inertia, axes);
    const Quat toBody = conjugate(axes);
    const Vec3 at = com.f();
    sh->lo = Vec3(1e30f);
    sh->hi = Vec3(-1e30f);
    sh->thin = 1e30f;
    for (const Part& p : parts) {
        RigidShape s = p.s;
        s.c = rotate(toBody, (Vec3d(p.s.c) - com).f());
        s.q = normalize(toBody * p.s.q);
        const Vec3 ax = rotate(s.q, Vec3(1, 0, 0)), ay = rotate(s.q, Vec3(0, 1, 0)), az = rotate(s.q, Vec3(0, 0, 1));
        if (s.hull) {
            for (const Vec3& v : s.hull->verts) {
                const Vec3 w = s.c + rotate(s.q, v);
                sh->lo = minV(sh->lo, w);
                sh->hi = maxV(sh->hi, w);
                sh->reach = std::max(sh->reach, length(w));
            }
        } else {
            const Vec3 h = s.half;
            const Vec3 e(std::fabs(ax.x) * h.x + std::fabs(ay.x) * h.y + std::fabs(az.x) * h.z + s.radius,
                         std::fabs(ax.y) * h.x + std::fabs(ay.y) * h.y + std::fabs(az.y) * h.z + s.radius,
                         std::fabs(ax.z) * h.x + std::fabs(ay.z) * h.y + std::fabs(az.z) * h.z + s.radius);
            sh->lo = minV(sh->lo, s.c - e);
            sh->hi = maxV(sh->hi, s.c + e);
            for (int k = 0; k < 8; ++k)
                sh->reach = std::max(sh->reach, s.radius + length(s.c + ax * ((k & 1) ? h.x : -h.x) + ay * ((k & 2) ? h.y : -h.y) +
                                                                  az * ((k & 4) ? h.z : -h.z)));
        }
        sh->thin = std::min(sh->thin, p.thin);
        sh->volume += p.volume;
        sh->list.push_back(std::move(s));
    }
    out.shape = RigidShapeKind::Compound;
    out.half = maxV(-sh->lo, sh->hi);
    out.radius = 0.0f;
    out.shapes = sh;
    out.modelQ = toBody;
    out.modelAt = -rotate(toBody, at);
    rigidSetMass(out, (float)M);
    out.placeModel(pos, rot);
    return true;
}

} // namespace

bool makeBody(const ShapeIn* in, int n, const Vec3& pos, const Quat& rot, RigidBody& out) {
    std::vector<Part> parts;
    for (int i = 0; i < n; ++i) {
        Part p;
        if (in[i].shape && measure(in[i], p)) parts.push_back(std::move(p));
    }
    return assemble(parts, pos, rot, out);
}

static void addPiece(const PropPiece& piece, int index, std::vector<Part>& parts) {
    const size_t first = parts.size();
    float vol = 0.0f;
    for (const PropShape& s : piece.shapes) {
        ShapeIn in;
        in.shape = &s;
        in.material = piece.material;
        in.piece = index;
        Part p;
        if (!measure(in, p)) continue;
        vol += p.volume;
        parts.push_back(std::move(p));
    }
    if (piece.mass > 0.0f)
        for (size_t i = first; i < parts.size(); ++i) parts[i].mass = piece.mass * parts[i].volume / vol;
}

bool makeBody(const PropPiece& piece, const Vec3& pos, const Quat& rot, RigidBody& out) {
    std::vector<Part> parts;
    addPiece(piece, 0, parts);
    return assemble(parts, pos, rot, out);
}

bool makeBody(const PropDef& def, const int* pieces, int n, const Vec3& pos, const Quat& rot, RigidBody& out) {
    std::vector<Part> parts;
    for (int i = 0; i < n; ++i)
        if (pieces[i] >= 0 && pieces[i] < (int)def.pieces.size()) addPiece(def.pieces[(size_t)pieces[i]], pieces[i], parts);
    return assemble(parts, pos, rot, out);
}

bool makeBody(const PropDef& def, const Vec3& pos, const Quat& rot, RigidBody& out) {
    std::vector<Part> parts;
    for (int i = 0; i < (int)def.pieces.size(); ++i) addPiece(def.pieces[(size_t)i], i, parts);
    return assemble(parts, pos, rot, out);
}

} // namespace pm
