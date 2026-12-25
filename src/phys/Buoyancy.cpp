// =============================================================================
//  Buoyancy.cpp - cutting a shape by the surface, and the forces that follow.
// =============================================================================
#include "Buoyancy.h"
#include "Hull.h"
#include <algorithm>
#include <cmath>

namespace pm {

// Added mass of a body well under water, as a share of the water it displaces:
// 0.5 for a ball, 0.64 to 0.67 for a cube. Turning, a square section takes
// 0.27 of the inertia of the water in it along (Newman, Marine Hydrodynamics).
static const float kAdded = 0.64f, kAddedTurn = 0.27f;
// Pressure on the faces that go into the flow and those that come out of it,
// as shares of rho v^2 / 2: together a cube's 1.05, and a ball's 0.5.
static const float kFront = 0.75f, kBack = 0.30f;
// Damping by the waves a bobbing thing makes, as a share of critical: a box
// as wide as it is deep has 0.1 to 0.2 in heave.
static const float kWaves = 0.13f;
static const float kLook = 0.05f;           // s between looks at the water

static Vec3 mul(const Vec3& a, const Vec3& b) { return Vec3(a.x * b.x, a.y * b.y, a.z * b.z); }

struct Buoyancy::Cut {
    float V = 0.0f;                         // m^3 under
    float D = 0.0f;                         // m^3 of water kept out by that
    Vec3  VC, DC;                           // times their middles, about the body's
    float loose = 0.0f;                     // m^3 of water inside, free to run in and out
    // The outline at the surface, times the share of it that is closed.
    float A = 0.0f, Ax = 0.0f, Az = 0.0f, Axx = 0.0f, Azz = 0.0f, Axz = 0.0f;
    Vec3  F, T;                             // drag
    float width = 0.0f;
    float skin = 0.0f;                      // m^2 of its faces under
};

// ----------------------------------------------------------- the shapes ---
static float meshVolume(const std::vector<Vec3>& v, const std::vector<int>& idx, int first, int count) {
    float s = 0.0f;
    for (int i = 1; i + 1 < count; ++i)
        s += dot(v[(size_t)idx[(size_t)first]], cross(v[(size_t)idx[(size_t)(first + i)]], v[(size_t)idx[(size_t)(first + i + 1)]]));
    return s / 6.0f;
}

void Buoyancy::addShape(Type& t, const PropShape& s, const Vec3& at, const Quat& q, float share) {
    Shape o;
    o.c = at + rotate(q, s.c);
    o.q = normalize(q * s.q);
    o.share = clampf(share, 0.0f, 1.0f);
    auto face = [&](std::initializer_list<int> f, bool split) {
        o.faces.push_back({ (int)o.idx.size(), (int)f.size(), split });
        o.idx.insert(o.idx.end(), f);
    };
    if (s.kind == PropShapeKind::Sphere) {
        o.ball = true;
        o.r = s.radius;
        o.volume = 4.0f / 3.0f * PI * s.radius * s.radius * s.radius;
    } else if (s.kind == PropShapeKind::Capsule) {
        // Eight sides and round enough ends, blown up to the true volume.
        o.round = true;
        const float r = s.radius, h = s.half.y;
        const float y[5] = { -h - 0.8f * r, -h, 0.0f, h, h + 0.8f * r }, w[5] = { 0.6f * r, r, r, r, 0.6f * r };
        for (int k = 0; k < 5; ++k)
            for (int i = 0; i < 8; ++i) {
                const float a = 2.0f * PI * ((float)i + 0.5f) / 8.0f;
                o.v.push_back(Vec3(w[k] * std::cos(a), y[k], w[k] * std::sin(a)));
            }
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < 8; ++i) {
                const int j = (i + 1) % 8;
                face({ k * 8 + i, k * 8 + 8 + i, k * 8 + 8 + j, k * 8 + j }, false);
            }
        face({ 0, 1, 2, 3, 4, 5, 6, 7 }, false);
        face({ 39, 38, 37, 36, 35, 34, 33, 32 }, false);
        float V = 0.0f;
        for (const Face& f : o.faces) V += meshVolume(o.v, o.idx, f.first, f.count);
        o.volume = PI * r * r * (2.0f * h + 4.0f / 3.0f * r);
        const float k = std::cbrt(o.volume / V);
        for (Vec3& p : o.v) p = p * k;
    } else if (s.kind == PropShapeKind::Hull) {
        const auto h = makeHull(s.points);
        if (!h) return;
        o.v = h->verts;
        for (Vec3& p : o.v) p += h->com;
        // In fans of at most ten corners: as many as a cut face has room for.
        for (const Hull::Face& f : h->faces)
            for (int k = 1; k + 1 < f.count; k += 8) {
                const int n = std::min(9, (int)f.count - k);
                o.faces.push_back({ (int)o.idx.size(), n + 1, f.count <= 4 });
                o.idx.push_back(h->loop[f.first]);
                for (int j = 0; j < n; ++j) o.idx.push_back(h->loop[(size_t)(f.first + k + j)]);
            }
        o.volume = h->volume;
    } else {
        const Vec3 lo = -s.half, hi = s.half;
        for (int i = 0; i < 8; ++i) o.v.push_back(Vec3(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z));
        face({ 0, 4, 6, 2 }, true);
        face({ 1, 3, 7, 5 }, true);
        face({ 0, 1, 5, 4 }, true);
        face({ 2, 6, 7, 3 }, true);
        face({ 0, 2, 3, 1 }, true);
        face({ 4, 5, 7, 6 }, true);
        const Vec3 d = hi - lo;
        o.volume = d.x * d.y * d.z;
    }
    if (o.volume <= 0.0f) return;
    t.skin += 4.0f * PI * o.r * o.r;
    for (const Face& f : o.faces)
        for (int k = 1; k + 1 < f.count; ++k) {
            const Vec3 a = o.v[(size_t)o.idx[(size_t)f.first]];
            t.skin += 0.5f * length(cross(o.v[(size_t)o.idx[(size_t)(f.first + k)]] - a, o.v[(size_t)o.idx[(size_t)(f.first + k + 1)]] - a));
        }
    t.volume += o.volume;
    t.shapes.push_back(std::move(o));
}

// Are the boards of a thing spread evenly round its box? A crate is, and one
// box with gaps does for it. A table is not: its top holds it up, and it lies
// on it.
static bool evenlySpread(const PropDef& def, const PropMass& m) {
    float part[8] = {}, most = 0.0f, all = 0.0f;
    const Vec3 mid = (m.lo + m.hi) * 0.5f;
    for (const PropPiece& p : def.pieces)
        for (const PropShape& s : p.shapes) {
            // By the shape's own box, near enough for sharing it out.
            Vec3 c, h;
            Quat q;
            propShapeBox(s, c, q, h);
            const Vec3 x = rotate(q, Vec3(h.x, 0, 0)), y = rotate(q, Vec3(0, h.y, 0)), z = rotate(q, Vec3(0, 0, h.z));
            const Vec3 e(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x), std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                         std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
            const Vec3 lo = c - e, hi = c + e;
            auto side = [](float l, float h, float c, int up) {
                return clampf(up ? (h - c) / std::max(h - l, 1e-6f) : (c - l) / std::max(h - l, 1e-6f), 0.0f, 1.0f);
            };
            const float v = e.x * e.y * e.z;
            for (int i = 0; i < 8; ++i)
                part[i] += v * side(lo.x, hi.x, mid.x, i & 1) * side(lo.y, hi.y, mid.y, (i >> 1) & 1) * side(lo.z, hi.z, mid.z, i >> 2);
        }
    for (float v : part) { most = std::max(most, v); all += v; }
    return most <= 1.3f * all / 8.0f;
}

const Buoyancy::Type& Buoyancy::typeOf(int type, PropHandle h) {
    if ((int)m_types.size() <= type) m_types.resize((size_t)type + 1);
    if (m_types[(size_t)type]) return *m_types[(size_t)type];
    auto t = std::make_unique<Type>();
    const PropDef& def = m_props->def(type);
    const PropMass& m = m_props->massOf(type);
    // The model's axes in the body's, from where the two are now.
    const RigidBody& b = m_props->phys().rigids().body(m_props->body(h));
    const Quat q = normalize(conjugate(b.q) * m_props->rot(h));
    const Vec3 at = rotate(conjugate(b.q), m_props->pos(h) - b.x);

    size_t n = 0;
    for (const PropPiece& p : def.pieces) n += p.shapes.size();
    if (n == 1) {
        addShape(*t, def.pieces[0].shapes[0], at, q, m.solid / m.outside + def.hollow);
    } else if (def.hollow > 0.0f || n > 12 || evenlySpread(def, m)) {
        PropShape box;
        box.c = (m.lo + m.hi) * 0.5f;
        box.half = (m.hi - m.lo) * 0.5f;
        addShape(*t, box, at, q, m.solid / m.outside + def.hollow);
    } else {
        for (const PropPiece& p : def.pieces) {
            // Each as heavy as its stuff, whatever its weight was set to.
            float v = 0.0f;
            const size_t first = t->shapes.size();
            for (const PropShape& s : p.shapes) addShape(*t, s, at, q, 1.0f);
            for (size_t i = first; i < t->shapes.size(); ++i) v += t->shapes[i].volume;
            if (p.mass > 0.0f && v > 0.0f)
                for (size_t i = first; i < t->shapes.size(); ++i)
                    t->shapes[i].share = clampf(p.mass / (physMaterial(p.material).density * v), 0.0f, 1.0f);
        }
    }
    t->room = clampf(def.hollow, 0.0f, 0.999f) * m.outside;
    t->leak = def.leak;
    const Vec3 e = (m.hi - m.lo) * 0.5f, hx = rotate(q, Vec3(e.x, 0, 0)), hy = rotate(q, Vec3(0, e.y, 0)), hz = rotate(q, Vec3(0, 0, e.z));
    t->half = Vec3(std::fabs(hx.x) + std::fabs(hy.x) + std::fabs(hz.x), std::fabs(hx.y) + std::fabs(hy.y) + std::fabs(hz.y),
                   std::fabs(hx.z) + std::fabs(hy.z) + std::fabs(hz.z));
    t->reach = rigidReach(b);
    m_types[(size_t)type] = std::move(t);
    return *m_types[(size_t)type];
}

// ----------------------------------------------------------- the water ----
void Buoyancy::init(PropWorld& props, WaterFn water, void* user) {
    shutdown();
    m_props = &props;
    m_water = water;
    m_user = user;
    m_hits.reserve(64);
    props.phys().addHook(this);
}

void Buoyancy::shutdown() {
    if (!m_props) return;
    // Out of the water: every body its own weight again.
    for (size_t i = 0; i < m_state.size() && (int)i < m_props->slots(); ++i) {
        const PropHandle h = m_props->at((int)i);
        State& s = m_state[i];
        if (!m_props->alive(h) || s.gen != h.gen || !s.heavy) continue;
        RigidBody& b = m_props->phys().rigids().body(m_props->body(h));
        b.invMass = s.dryInvMass;
        b.invI = s.dryInvI;
        m_props->wet(h).added = 0.0f;
    }
    m_props->phys().removeHook(this);
    m_props = nullptr;
    m_types.clear();
    m_state.clear();
    m_hits.clear();
}

float Buoyancy::under(PropHandle h) const {
    if (!m_props || !m_props->alive(h) || h.index >= (int)m_state.size() || m_state[(size_t)h.index].gen != h.gen) return 0.0f;
    const int type = m_props->type(h);
    if (type >= (int)m_types.size() || !m_types[(size_t)type]) return 0.0f;
    return clampf(m_state[(size_t)h.index].sub / m_types[(size_t)type]->volume, 0.0f, 1.0f);
}

// Three points round the thing, and the plane through them. The plane in use
// goes over to it by the next look, so the surface never jumps under a thing.
bool Buoyancy::look(const RigidBody& b, const Type& t, State& s, float ahead) {
    const Vec3 X = rotate(b.q, Vec3(t.half.x, 0, 0)), Y = rotate(b.q, Vec3(0, t.half.y, 0)), Z = rotate(b.q, Vec3(0, 0, t.half.z));
    // Its longest way lying down, and across.
    Vec3 L = X;
    if (lengthXZ(Y) > lengthXZ(L)) L = Y;
    if (lengthXZ(Z) > lengthXZ(L)) L = Z;
    const float along = lengthXZ(L);
    const Vec3 d = along > 1e-4f ? Vec3(L.x / along, 0, L.z / along) : Vec3(1, 0, 0);
    const Vec3 e(-d.z, 0, d.x);
    const float across = std::fabs(dot(X, e)) + std::fabs(dot(Y, e)) + std::fabs(dot(Z, e));
    const float a = std::max(0.6f * along, 0.15f), c = std::max(0.6f * across, 0.15f);
    const float px[3] = { a, -a, -a }, pz[3] = { 0.0f, c, -c };
    const double now = m_props->phys().timeNow();
    WaterAt w[3];
    int n = 0, last = 0;
    bool ok[3];
    for (int i = 0; i < 3; ++i) {
        const Vec3 p = b.x + d * px[i] + e * pz[i];
        ok[i] = m_water(m_user, p.x, p.z, now, w[i]);
        if (ok[i]) { ++n; last = i; }
    }
    if (n == 0) return false;
    // Half over a quay: the water it has is flat.
    for (int i = 0; i < 3; ++i) if (!ok[i]) w[i] = w[last];
    const float h0 = 0.5f * w[0].height + 0.25f * (w[1].height + w[2].height);
    const float slopeL = (w[0].height - 0.5f * (w[1].height + w[2].height)) / (2.0f * a);
    const float slopeC = (w[1].height - w[2].height) / (2.0f * c);
    const Vec3 top = w[0].vel * 0.5f + (w[1].vel + w[2].vel) * 0.25f;
    s.felt = std::exp(-w[0].fade * std::max(h0 - b.x.y, 0.0f));
    const Vec3 u = top * s.felt;
    const float gx = clampf(d.x * slopeL + e.x * slopeC, -1.5f, 1.5f), gz = clampf(d.z * slopeL + e.z * slopeC, -1.5f, 1.5f);
    const float h1 = h0 + top.y * ahead;                      // by the next look
    if (!s.known) {
        s.h = h0; s.gx = gx; s.gz = gz; s.u = u;
        s.dh = top.y; s.dgx = s.dgz = 0.0f; s.du = Vec3();
    } else {
        s.h += s.gx * (b.x.x - s.ox) + s.gz * (b.x.z - s.oz);
        s.dh = (h1 - s.h) / ahead;
        s.dgx = (gx - s.gx) / ahead;
        s.dgz = (gz - s.gz) / ahead;
        s.du = (u - s.u) / ahead;
    }
    s.ox = b.x.x;
    s.oz = b.x.z;
    s.known = true;
    return true;
}

// --------------------------------------------------------------- the cut ---
// Everything about the body's middle at `x` (there: 0, 0, 0), world axes.
void Buoyancy::cutShape(const Shape& s, const RigidBody& b, const Vec3& x, const Quat& q, const State& st, Cut& c) const {
    const Vec3 at = rotate(q, s.c);
    const float H = st.h + st.gx * (x.x - st.ox) + st.gz * (x.z - st.oz) - x.y;    // over the middle
    const float half = 0.5f * density;
    const Vec3 rel = b.v - st.u;

    if (s.ball) {
        // Along the plane's own normal: a cap.
        const float nl = 1.0f / std::sqrt(1.0f + st.gx * st.gx + st.gz * st.gz);
        const Vec3 n(-st.gx * nl, nl, -st.gz * nl);
        const float d = clampf((H + st.gx * at.x + st.gz * at.z - at.y) * nl, -s.r, s.r);   // middle under the plane by
        const float k = d + s.r;
        if (k <= 0.0f) return;
        const float V = PI * k * k * (s.r - k / 3.0f);
        const float down = k >= 2.0f * s.r ? 0.0f : 0.75f * (2.0f * s.r - k) * (2.0f * s.r - k) / (3.0f * s.r - k);
        const Vec3 m = at - n * down;
        c.V += V;
        c.VC += m * V;
        c.D += V * s.share;
        c.DC += m * (V * s.share);
        c.skin += 2.0f * PI * s.r * k;
        const float r2 = std::max(s.r * s.r - d * d, 0.0f), A = PI * r2 * s.share;
        const Vec3 o = at + n * d;
        c.A += A;
        c.Ax += A * o.x;
        c.Az += A * o.z;
        c.Axx += A * (o.x * o.x + 0.25f * r2);
        c.Azz += A * (o.z * o.z + 0.25f * r2);
        c.Axz += A * o.x * o.z;
        c.width = std::max(c.width, 2.0f * s.r);
        const float v = length(rel);
        const Vec3 F = rel * (-half * (0.67f * kFront) * PI * s.r * s.r * (V / s.volume) * v);
        c.F += F;
        c.T += cross(m, F) - b.w * (0.02f * density * V * s.r * s.r * (1.0f + length(b.w)));
        return;
    }

    Quat turn = normalize(q * s.q);
    if (s.round) {
        // Always the same way up, however far it has rolled: the flats of
        // the eight sides are ours, not the barrel's.
        const Vec3 y = rotate(turn, Vec3(0, 1, 0));
        Vec3 xx = cross(y, Vec3(0, 1, 0));
        xx = lengthSq(xx) > 1e-6f ? normalize(xx) : normalizeSafe(rotate(turn, Vec3(1, 0, 0)), Vec3(1, 0, 0));
        const Quat up = fromTo(Vec3(0, 1, 0), y);
        const Vec3 x0 = rotate(up, Vec3(1, 0, 0));
        turn = normalize(Quat::axisAngle(y, std::atan2(dot(cross(x0, xx), y), dot(x0, xx))) * up);
    }
    Vec3  p[40];
    float d[40];
    const int nv = (int)s.v.size();
    int under = 0;
    for (int i = 0; i < nv; ++i) {
        p[i] = at + rotate(turn, s.v[(size_t)i]);
        d[i] = H + st.gx * p[i].x + st.gz * p[i].z - p[i].y;
        under += d[i] > 0.0f;
    }
    if (under == 0) return;
    const Vec3 o(0.0f, H, 0.0f);                // on the plane: the cut itself adds nothing from here
    float V = 0.0f, A = 0.0f, Ax = 0.0f, Az = 0.0f, Axx = 0.0f, Azz = 0.0f, Axz = 0.0f;
    Vec3 VC;
    for (const Face& f : s.faces) {
        Vec3 g[12];
        int n = 0;
        Vec3 in, out;
        bool cut = false;
        for (int k = 0; k < f.count; ++k) {
            const int i = s.idx[(size_t)(f.first + k)], j = s.idx[(size_t)(f.first + (k + 1 == f.count ? 0 : k + 1))];
            if (d[i] > 0.0f) g[n++] = p[i];
            if ((d[i] > 0.0f) != (d[j] > 0.0f)) {
                const Vec3 m = p[i] + (p[j] - p[i]) * (d[i] / (d[i] - d[j]));
                g[n++] = m;
                (d[i] > 0.0f ? out : in) = m;
                cut = true;
            }
        }
        if (n < 3) continue;
        if (cut) {
            // The face's edge along the surface, run backwards: the outline.
            const float cr = in.x * out.z - out.x * in.z;
            A += 0.5f * cr;
            Ax += (in.x + out.x) * cr / 6.0f;
            Az += (in.z + out.z) * cr / 6.0f;
            Axx += (in.x * in.x + in.x * out.x + out.x * out.x) * cr / 12.0f;
            Azz += (in.z * in.z + in.z * out.z + out.z * out.z) * cr / 12.0f;
            Axz += (in.x * out.z + 2.0f * in.x * in.z + 2.0f * out.x * out.z + out.x * in.z) * cr / 24.0f;
        }
        Vec3 S, mid;
        for (int k = 0; k < n; ++k) mid += g[k];
        mid = mid / (float)n;
        for (int k = 1; k + 1 < n; ++k) {
            const Vec3 e = cross(g[k] - g[0], g[k + 1] - g[0]);
            S += e;
            const float v = dot(g[0] - o, e) / 6.0f;
            V += v;
            VC += (o + g[0] + g[k] + g[k + 1]) * (0.25f * v);
        }
        const float S2 = length(S);
        if (S2 < 1e-9f) continue;
        const Vec3 nf = S / S2;
        c.skin += 0.5f * S2;
        auto press = [&](const Vec3& r, float area) {
            const float vn = dot(rel + cross(b.w, r), nf);
            const Vec3 F = nf * (-half * (vn > 0.0f ? kFront : kBack) * area * vn * std::fabs(vn));
            c.F += F;
            c.T += cross(r, F);
        };
        if (!f.split) { press(mid, 0.5f * S2); continue; }
        // A side turning about its own middle pushes with one half and is
        // pushed on the other: four corners of it, not one middle.
        for (int k = 0; k < n; ++k) {
            const Vec3& a0 = g[k];
            const Vec3& a1 = g[k + 1 == n ? 0 : k + 1];
            press((mid + a0 + a1) * (1.0f / 3.0f), 0.5f * length(cross(a0 - mid, a1 - mid)));
        }
    }
    if (V <= 0.0f) return;
    c.V += V;
    c.VC += VC;
    c.D += V * s.share;
    c.DC += VC * s.share;
    if (A < 0.0f) { A = -A; Ax = -Ax; Az = -Az; Axx = -Axx; Azz = -Azz; Axz = -Axz; }
    c.A += A * s.share;
    c.Ax += Ax * s.share;
    c.Az += Az * s.share;
    c.Axx += Axx * s.share;
    c.Azz += Azz * s.share;
    c.Axz += Axz * s.share;
    c.width = std::max(c.width, 2.0f * std::sqrt(std::max(A, 0.0f) / PI));
}

// ----------------------------------------------------------- the forces ---
// The body as heavy as it is with the water in it and round it.
void Buoyancy::setMass(RigidBody& b, const Type& t, State& s, PropWorld::Wet& wet, float added) const {
    if (added <= 0.0f && wet.inside <= 0.0f) {
        if (s.heavy) { b.invMass = s.dryInvMass; b.invI = s.dryInvI; }
        s.heavy = false;
        wet.added = 0.0f;
        return;
    }
    if (!s.heavy) { s.dryInvMass = b.invMass; s.dryInvI = b.invI; s.heavy = true; }
    const float in = density * wet.inside;
    b.invMass = 1.0f / (1.0f / s.dryInvMass + in + added);
    const float turn = (kAddedTurn / kAdded * added + 0.5f * in) / 3.0f;
    const Vec3 e(t.half.x * t.half.x, t.half.y * t.half.y, t.half.z * t.half.z);
    b.invI = Vec3(1.0f / (1.0f / s.dryInvI.x + turn * (e.y + e.z)), 1.0f / (1.0f / s.dryInvI.y + turn * (e.x + e.z)),
                  1.0f / (1.0f / s.dryInvI.z + turn * (e.x + e.y)));
    wet.added = added;
}

// Where the middle of the water inside is: it lies in the lowest `share` of
// the thing, level. The level is looked for from where it stood last time.
Vec3 Buoyancy::insideAt(const Type& t, const RigidBody& b, const Vec3& x, const Quat& q, float share, State& s) const {
    State flat;
    flat.ox = x.x;
    flat.oz = x.z;
    const float R = t.reach;
    Cut c;
    for (int i = 0; i < 4; ++i) {
        flat.h = x.y + s.pool;
        c = Cut();
        for (const Shape& sh : t.shapes) cutShape(sh, b, x, q, flat, c);
        const float off = share * t.volume - c.V;
        if (std::fabs(off) < 0.002f * t.volume) break;
        // By the size of its surface there; past the end of it, back inside.
        s.pool = clampf(s.pool + clampf(off / std::max(c.A, 0.1f * t.volume / R), -0.3f * R, 0.3f * R), -R, R);
    }
    return c.V > 0.0f ? c.VC / c.V : Vec3();
}

void Buoyancy::act(PropHandle h, RigidBody& b, const Type& t, State& s, float dt) {
    PropWorld::Wet& wet = m_props->wet(h);
    const float g = length(m_props->phys().gravity);
    // The force is held through two steps while the solver moves by quarters
    // of one, which comes out as a spring read 7/16 of that late: the thing
    // would bob higher every time. Read it as early.
    const float early = 0.4375f * dt;
    const Vec3 x = b.x + b.v * early;
    Quat q = b.q;
    const Quat dq = Quat(b.w.x, b.w.y, b.w.z, 0.0f) * b.q;
    q = normalize(Quat(q.x + dq.x * 0.5f * early, q.y + dq.y * 0.5f * early, q.z + dq.z * 0.5f * early, q.w + dq.w * 0.5f * early));
    Cut c;
    for (const Shape& sh : t.shapes) cutShape(sh, b, x, q, s, c);

    // ---- water in and out through the gaps ----
    float inside = std::min(wet.inside, t.room);
    bool filling = false;
    if (t.leak > 0.0f && t.room > 0.0f && (c.V > 0.0f || inside > 0.0f)) {
        const float f = clampf(c.V / t.volume, 0.0f, 1.0f), full = inside / t.room;
        const Vec3 up(std::fabs(rotate(b.q, Vec3(1, 0, 0)).y), std::fabs(rotate(b.q, Vec3(0, 1, 0)).y), std::fabs(rotate(b.q, Vec3(0, 0, 1)).y));
        // The gaps are all round it. As much of them as is under water lets it
        // in, by as much as the water stands higher outside. All of it under,
        // the air has to get out by the same gaps: half of them are left.
        const float wetSkin = clampf(c.skin / t.skin, 0.0f, 1.0f);
        const float head = 2.0f * dot(up, t.half) * (f - full);
        const float gaps = t.leak * (head > 0.0f ? wetSkin * (f > 0.99f ? 0.5f : 1.0f) : 0.5f);
        const float flow = (head > 0.0f ? 0.6f : -0.6f) * gaps * std::sqrt(2.0f * g * std::fabs(head));
        const float next = clampf(inside + flow * dt, 0.0f, t.room);
        filling = std::fabs(next - inside) > 1e-5f * dt;
        inside = next < 1e-5f ? 0.0f : next;
    }

    if (c.V <= 0.0f) {
        if (s.heavy || inside > 0.0f) { wet.inside = inside; setMass(b, t, s, wet, 0.0f); }
        s.sub = 0.0f;
        s.sunk = false;
        s.slam = s.slamT = 0.0f;
        s.quiet += dt;
        if (filling) b.still = 0.0f;
        return;
    }

    // ---- the water it takes along ----
    // Picked up at the middle of what is under, at the water's speed; left
    // behind again without a word.
    const Vec3 mid = c.VC / c.V;
    const float added = density * (kAdded * c.V + 0.5f * (c.V - c.D));
    if (s.slamT <= 0.0f) s.slamV = length(b.v - s.u);
    const float more = added - wet.added + density * std::max(inside - wet.inside, 0.0f);
    if (more > 0.0f) {
        const Vec3 rel = b.pointVel(b.x + mid) - s.u;
        const float v = length(rel);
        if (v > 1e-4f) {
            const Vec3 n = rel / v;
            const float J = v / (1.0f / more + rigidInvMassAt(b, mid, n));
            s.slam += 0.5f * J * v;
            b.v -= n * (J * b.invMass);
            b.w += rotate(b.q, mul(b.invI, rotate(conjugate(b.q), cross(mid, n * -J))));
        }
    }
    const float was = s.sub;
    // No water is so still that a drum stands on end in it: a push nobody
    // sees, for what only a perfect balance holds up.
    if (was <= 0.0f && !t.shapes[0].ball) {
        const float a = 2.4f * (float)h.index;
        b.w += Vec3(std::cos(a), 0.0f, std::sin(a)) * 0.04f;
    }
    wet.inside = inside;
    setMass(b, t, s, wet, added);

    // ---- what holds it up ----
    // The surface's slope leans on it too: water on a slope is on its way down
    // it, and takes along what floats.
    const Vec3 lift = Vec3(-s.gx * s.felt, 1.0f, -s.gz * s.felt) * (density * g * c.D);
    // The water it takes along goes where water goes: in a swell that is up
    // and down by itself.
    s.F = lift + Vec3(0, added * g, 0) + clampLength(s.du, g) * added;
    s.T = cross(c.DC / std::max(c.D, 1e-9f), lift);

    if (inside > 0.002f * t.room && inside < 0.995f * t.room)
        s.T += cross(insideAt(t, b, x, q, inside / t.room, s), Vec3(0, -density * g * inside, 0));

    // ---- what slows it down ----
    Vec3 F = c.F, T = c.T;
    if (c.A > 1e-6f) {
        const float k = 2.0f * kWaves * std::sqrt(density * g * b.mass() / c.A);     // per m^2
        const float vy = b.v.y - s.u.y;
        F.y -= k * (vy * c.A + b.w.z * c.Ax - b.w.x * c.Az);
        T.x += k * (vy * c.Az + b.w.z * c.Axz - b.w.x * c.Azz);
        T.z -= k * (vy * c.Ax + b.w.z * c.Axx - b.w.x * c.Axz);
        // Sideways it makes smaller ones.
        const Vec3 side(b.v.x - s.u.x, 0.0f, b.v.z - s.u.z);
        F -= side * (0.25f * k * c.A);
        T.y -= 0.25f * k * (c.Axx + c.Azz) * b.w.y;
    }
    // Never more than what would stop it: the whole of it as one drag, taken
    // at the step's end.
    const Vec3 lT = rotate(conjugate(b.q), T);
    const float power = -(dot(F, b.v - s.u) + dot(T, b.w));
    const float gain = dot(F, F) * b.invMass + dot(lT, mul(lT, b.invI));
    const float ease = power > 1e-9f ? 1.0f / (1.0f + dt * gain / power) : (gain > 0.0f ? 0.5f : 1.0f);
    s.F += F * ease;
    s.T += T * ease;

    // ---- the splash ----
    if (s.slam > 0.0f) {
        if (s.slamT == 0.0f) s.slamAt = Vec3(b.x.x + mid.x, b.x.y + (s.h - b.x.y) + s.gx * (b.x.x - s.ox) + s.gz * (b.x.z - s.oz), b.x.z + mid.z);
        s.slamT += dt;
        // It is in, or has stopped going in.
        if (c.V >= 0.98f * t.volume || c.V <= was || s.slamT > 0.25f) {
            const float least = 0.02f + 0.01f * m_props->mass(h);
            if (s.slam > least && s.slamV > 0.4f && s.quiet > 0.15f && m_hits.size() < 64) {
                m_hits.push_back({ h, s.slamAt, s.slam, s.slamV, std::max(c.width, std::cbrt(c.V)) });
                s.quiet = 0.0f;
            }
            s.slam = s.slamT = 0.0f;
        }
    }
    s.quiet += dt;
    s.sub = c.V;
    s.sunk = c.V >= 0.98f * t.volume;
    // On water that moves nothing goes to sleep, nor while it fills up; and
    // what bobs is slow at the top of it: the ground's idea of still is a
    // centimetre too high here.
    if ((!s.sunk && (std::fabs(s.u.y) > 0.01f || lengthXZ(s.u) > 0.03f)) || filling || length(b.v) + length(b.w) * 0.3f > 0.008f) b.still = 0.0f;
}

void Buoyancy::beforeStep(float stepDt) {
    if (!m_water) return;
    if ((int)m_state.size() < m_props->slots()) m_state.resize((size_t)m_props->slots());
    RigidSet& rs = m_props->phys().rigids();
    ++m_step;
    // Every other step, half of them in each: water is slow.
    const float dt = 2.0f * stepDt;
    for (int i = 0; i < m_props->slots(); ++i) {
        const PropHandle h = m_props->at(i);
        if (h.index < 0) continue;
        State& s = m_state[(size_t)i];
        if (s.gen != h.gen) {
            s = State();
            s.gen = h.gen;
            // Not all in the same step.
            s.left = kLook * (float)(i % 12) / 12.0f;
        }
        RigidBody& b = rs.body(m_props->body(h));
        if (((m_step + i) & 1) != 0) {
            if (b.awake) { b.force += s.F; b.torque += s.T; }
            continue;
        }
        s.left -= dt;
        if (!b.awake && !(s.left <= 0.0f && moved(b, s, rigidReach(b)))) { s.slept = true; continue; }
        if (!b.awake) rs.wakeGroup(b.group);
        if (s.slept) {
            // Something woke it: what was known of the water may be old, and a
            // thing knocked off a quay falls faster than a sleeper is looked at.
            s.slept = false;
            s.left = 0.0f;
            if (s.sub <= 0.0f) s.known = false;
        }
        if (b.invMass <= 0.0f || b.kinematic) continue;
        s.F = s.T = Vec3();
        overWater(h, b, typeOf(m_props->type(h), h), s, dt);
        b.force += s.F;
        b.torque += s.T;
    }
}

// Has the water moved under a sleeper, or come up to one that lay dry?
bool Buoyancy::moved(const RigidBody& b, State& s, float r) {
    s.left = s.sub > 0.0f ? 0.5f : 2.0f;
    WaterAt w;
    const float now = s.h + s.gx * (b.x.x - s.ox) + s.gz * (b.x.z - s.oz);
    if (!m_water(m_user, b.x.x, b.x.z, m_props->phys().timeNow(), w)) {
        if (s.sub <= 0.0f) return false;
    } else if (s.sunk) {
        if (w.height > b.x.y + r) return false;
    } else if (s.sub > 0.0f) {
        if (std::fabs(w.height - now) < 0.01f && length(w.vel) < 0.03f) return false;
    } else if (w.height < b.x.y - r || (s.known && w.height <= now + 0.01f)) {
        return false;
    }
    s.left = 0.0f;
    return true;
}

void Buoyancy::overWater(PropHandle h, RigidBody& b, const Type& t, State& s, float dt) {
    // Put somewhere else by the game: that is other water.
    if (s.known && sq(b.x.x - s.ox) + sq(b.x.z - s.oz) > 4.0f) { s.known = false; s.left = 0.0f; }
    if (s.left <= 0.0f) {
        s.left = kLook;
        if (!look(b, t, s, kLook)) {
            // Ashore. What it had of the water it leaves there.
            s.known = false;
            s.left = std::min(0.25f, 2.0f / (1.0f + length(b.v)));
        }
    }
    if (!s.known) {
        if (s.heavy) { s.h = b.x.y - 1e3f; s.gx = s.gz = 0.0f; act(h, b, t, s, dt); }
        return;
    }
    // Well over it: nothing to work out, and no hurry to look again.
    const float over = b.x.y - t.reach - (s.h + s.gx * (b.x.x - s.ox) + s.gz * (b.x.z - s.oz));
    if (over > 0.3f && !s.heavy) {
        s.left = std::max(s.left, std::min(0.25f, over / (length(b.v) + 5.0f)));
        if (s.left > kLook) s.known = false;
        s.sub = 0.0f;
        s.sunk = false;
        return;
    }
    s.h += s.dh * dt;
    s.gx += s.dgx * dt;
    s.gz += s.dgz * dt;
    s.u += s.du * dt;
    act(h, b, t, s, dt);
}

} // namespace pm
