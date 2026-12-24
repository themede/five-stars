// =============================================================================
//  PropDef.cpp - what a prop weighs, the text it is written in, whether it
//  holds together on paper, and the props built in code.
// =============================================================================
#include "PropDef.h"
#include "Collide.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pm {

// ------------------------------------------------------------- weight -------
void propHullFaces(const std::vector<Vec3>& p, std::vector<std::vector<int>>& faces) {
    faces.clear();
    const int n = std::min((int)p.size(), 64);
    if (n < 4) return;
    Vec3 mid, lo(1e30f), hi(-1e30f);
    for (int i = 0; i < n; ++i) { mid += p[(size_t)i]; lo = minV(lo, p[(size_t)i]); hi = maxV(hi, p[(size_t)i]); }
    mid *= 1.0f / (float)n;
    const float eps = 1.0e-5f * std::max(length(hi - lo), 1.0e-3f);
    // Every plane through three corners with the rest on one side. Slow and
    // sure, and only ever run on a few dozen points when a thing is made.
    std::vector<int> on;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            for (int k = j + 1; k < n; ++k) {
                Vec3 m = cross(p[(size_t)j] - p[(size_t)i], p[(size_t)k] - p[(size_t)i]);
                const float l = length(m);
                if (l < 1.0e-10f) continue;
                m = m / l;
                if (dot(m, p[(size_t)i] - mid) < 0.0f) m = -m;
                bool out = false;
                on.clear();
                for (int a = 0; a < n && !out; ++a) {
                    const float s = dot(m, p[(size_t)a] - p[(size_t)i]);
                    if (s > eps) out = true;
                    else if (s > -eps) on.push_back(a);
                }
                if (out || on[0] != i || on[1] != j) continue;
                // Reported once: by its two lowest corners and the lowest one
                // off the line through them.
                int third = -1;
                for (size_t a = 2; a < on.size() && third < 0; ++a)
                    if (length(cross(p[(size_t)j] - p[(size_t)i], p[(size_t)on[a]] - p[(size_t)i])) > 1.0e-10f) third = on[a];
                if (third != k) continue;
                Vec3 c;
                for (int a : on) c += p[(size_t)a];
                c *= 1.0f / (float)on.size();
                Vec3 u = normalizeSafe(p[(size_t)on[0]] - c, Vec3(1, 0, 0));
                u = normalizeSafe(projectOnPlane(u, m), Vec3(1, 0, 0));
                const Vec3 v = cross(m, u);
                std::sort(on.begin(), on.end(), [&](int a, int b) {
                    const Vec3 da = p[(size_t)a] - c, db = p[(size_t)b] - c;
                    return std::atan2(dot(da, v), dot(da, u)) < std::atan2(dot(db, v), dot(db, u));
                });
                faces.push_back(on);
            }
}

SolidMass solidMass(const std::vector<Vec3>& p, const std::vector<int>& tri, float density) {
    // Tetrahedra from a point near the middle, signed: sums of the volume, the
    // first and the second moments. Doubles: a shard of glass is 1 cm^3.
    SolidMass out;
    if (p.empty()) return out;
    Vec3 o;
    for (const Vec3& v : p) o += v;
    o *= 1.0f / (float)p.size();
    double vol = 0.0, m1[3] = {}, m2[6] = {};     // xx yy zz xy xz yz
    for (size_t t = 0; t + 2 < tri.size(); t += 3) {
        const Vec3 a = p[(size_t)tri[t]] - o, b = p[(size_t)tri[t + 1]] - o, c = p[(size_t)tri[t + 2]] - o;
        const double d = (double)dot(a, cross(b, c));
        const double q[3][3] = { { a.x, b.x, c.x }, { a.y, b.y, c.y }, { a.z, b.z, c.z } };
        vol += d / 6.0;
        double s[3];
        for (int i = 0; i < 3; ++i) { s[i] = q[i][0] + q[i][1] + q[i][2]; m1[i] += d / 24.0 * s[i]; }
        auto second = [&](int i, int j) {
            return d / 120.0 * (s[i] * s[j] + q[i][0] * q[j][0] + q[i][1] * q[j][1] + q[i][2] * q[j][2]);
        };
        m2[0] += second(0, 0); m2[1] += second(1, 1); m2[2] += second(2, 2);
        m2[3] += second(0, 1); m2[4] += second(0, 2); m2[5] += second(1, 2);
    }
    if (vol <= 1.0e-15) return out;
    const double cx = m1[0] / vol, cy = m1[1] / vol, cz = m1[2] / vol, rho = density;
    out.mass = (float)(vol * rho);
    out.com = o + Vec3((float)cx, (float)cy, (float)cz);
    const double xx = m2[0] - vol * cx * cx, yy = m2[1] - vol * cy * cy, zz = m2[2] - vol * cz * cz;
    out.I = Vec3((float)(rho * (yy + zz)), (float)(rho * (xx + zz)), (float)(rho * (xx + yy)));
    out.P = Vec3((float)(-rho * (m2[3] - vol * cx * cy)), (float)(-rho * (m2[4] - vol * cx * cz)), (float)(-rho * (m2[5] - vol * cy * cz)));
    return out;
}

static SolidMass hullMass(const std::vector<Vec3>& pts, float density) {
    std::vector<std::vector<int>> f;
    propHullFaces(pts, f);
    std::vector<int> tri;
    for (const std::vector<int>& l : f)
        for (size_t k = 1; k + 1 < l.size(); ++k) { tri.push_back(l[0]); tri.push_back(l[k]); tri.push_back(l[k + 1]); }
    return solidMass(pts, tri, density);
}

float propShapeVolume(const PropShape& s) {
    const float r = s.radius;
    switch (s.kind) {
    case PropShapeKind::Sphere:  return 4.0f / 3.0f * PI * r * r * r;
    case PropShapeKind::Capsule: return PI * r * r * 2.0f * s.half.y + 4.0f / 3.0f * PI * r * r * r;
    case PropShapeKind::Box:     return 8.0f * s.half.x * s.half.y * s.half.z;
    case PropShapeKind::Hull:    return hullMass(s.points, 1.0f).mass;
    }
    return 0.0f;
}

// R diag(I) R^T.
static void turned(const Quat& q, const Vec3& I, Vec3& d, Vec3& o) {
    const Vec3 c[3] = { rotate(q, Vec3(1, 0, 0)), rotate(q, Vec3(0, 1, 0)), rotate(q, Vec3(0, 0, 1)) };
    const float k[3] = { I.x, I.y, I.z };
    d = Vec3(); o = Vec3();
    for (int i = 0; i < 3; ++i) {
        d += Vec3(c[i].x * c[i].x, c[i].y * c[i].y, c[i].z * c[i].z) * k[i];
        o += Vec3(c[i].x * c[i].y, c[i].x * c[i].z, c[i].y * c[i].z) * k[i];
    }
}

SolidMass massAdd(const SolidMass& a, const SolidMass& b) {
    if (a.mass <= 0.0f) return b;
    if (b.mass <= 0.0f) return a;
    SolidMass m;
    m.mass = a.mass + b.mass;
    const Vec3 d = b.com - a.com;
    m.com = a.com + d * (b.mass / m.mass);
    const float mu = a.mass * b.mass / m.mass;    // both parallel axis terms in one
    m.I = a.I + b.I + Vec3(d.y * d.y + d.z * d.z, d.x * d.x + d.z * d.z, d.x * d.x + d.y * d.y) * mu;
    m.P = a.P + b.P - Vec3(d.x * d.y, d.x * d.z, d.y * d.z) * mu;
    return m;
}

SolidMass pieceMass(const PropPiece& p) {
    SolidMass sum;
    const float rho = physMaterial(p.material).density;
    for (const PropShape& s : p.shapes) {
        SolidMass m;
        m.mass = propShapeVolume(s) * rho;
        m.com = s.c;
        Vec3 I;
        const float r = s.radius;
        switch (s.kind) {
        case PropShapeKind::Sphere: I = Vec3(0.4f * m.mass * r * r); break;
        case PropShapeKind::Capsule: {
            const float hl = s.half.y, mc = PI * r * r * 2.0f * hl * rho, ms = m.mass - mc;
            const float ix = mc * (r * r * 0.25f + hl * hl / 3.0f) + ms * (0.4f * r * r + hl * hl + 0.75f * hl * r);
            I = Vec3(ix, 0.5f * mc * r * r + 0.4f * ms * r * r, ix);
            break;
        }
        case PropShapeKind::Box: {
            const Vec3 h = s.half * s.half;
            I = Vec3(h.y + h.z, h.x + h.z, h.x + h.y) * (m.mass / 3.0f);
            break;
        }
        case PropShapeKind::Hull:
            m = hullMass(s.points, rho);
            m.com = s.c + rotate(s.q, m.com);
            break;
        }
        if (s.kind != PropShapeKind::Hull) turned(s.q, I, m.I, m.P);
        sum = massAdd(sum, m);
    }
    if (p.mass > 0.0f && sum.mass > 0.0f) {
        const float k = p.mass / sum.mass;
        sum.mass = p.mass;
        sum.I *= k;
        sum.P *= k;
    }
    return sum;
}

void massAxes(const SolidMass& m, Quat& q, Vec3& I) {
    // Jacobi. Already straight things (nearly all of them) come back unturned.
    double a[3][3] = { { m.I.x, m.P.x, m.P.y }, { m.P.x, m.I.y, m.P.z }, { m.P.y, m.P.z, m.I.z } };
    double v[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    const double tiny = 1.0e-7 * (std::fabs(a[0][0]) + std::fabs(a[1][1]) + std::fabs(a[2][2])) + 1.0e-30;
    for (int sweep = 0; sweep < 12; ++sweep) {
        bool done = true;
        for (int i = 0; i < 2; ++i)
            for (int j = i + 1; j < 3; ++j) {
                if (std::fabs(a[i][j]) <= tiny) continue;
                done = false;
                const double th = 0.5 * std::atan2(2.0 * a[i][j], a[j][j] - a[i][i]);
                const double c = std::cos(th), s = std::sin(th);
                for (int k = 0; k < 3; ++k) { const double x = a[k][i], y = a[k][j]; a[k][i] = c * x - s * y; a[k][j] = s * x + c * y; }
                for (int k = 0; k < 3; ++k) { const double x = a[i][k], y = a[j][k]; a[i][k] = c * x - s * y; a[j][k] = s * x + c * y; }
                for (int k = 0; k < 3; ++k) { const double x = v[k][i], y = v[k][j]; v[k][i] = c * x - s * y; v[k][j] = s * x + c * y; }
            }
        if (done) break;
    }
    const Vec3 x = normalize(Vec3((float)v[0][0], (float)v[1][0], (float)v[2][0]));
    const Vec3 y = normalize(Vec3((float)v[0][1], (float)v[1][1], (float)v[2][1]));
    q = quatFromBasis(x, y, cross(x, y));
    I = Vec3((float)a[0][0], (float)a[1][1], (float)a[2][2]);
}

void propShapeBox(const PropShape& s, Vec3& c, Quat& q, Vec3& half) {
    c = s.c;
    q = s.q;
    switch (s.kind) {
    case PropShapeKind::Sphere:  half = Vec3(s.radius); break;
    case PropShapeKind::Capsule: half = Vec3(s.radius, s.half.y + s.radius, s.radius); break;
    case PropShapeKind::Box:     half = s.half; break;
    case PropShapeKind::Hull: {
        Vec3 lo(1e30f), hi(-1e30f);
        for (const Vec3& p : s.points) { lo = minV(lo, p); hi = maxV(hi, p); }
        half = (hi - lo) * 0.5f;
        c = s.c + rotate(s.q, (lo + hi) * 0.5f);
        break;
    }
    }
}

// --------------------------------------------------------------- text -------
namespace {

struct Words {
    const char* p;
    explicit Words(const char* s) : p(s) {}
    // The next word of this line; empty at its end.
    std::string next() {
        while (*p == ' ' || *p == '\t' || *p == '\r') ++p;
        const char* b = p;
        if (*p == '#') return std::string();
        while (*p && *p != '\n' && *p != ' ' && *p != '\t' && *p != '\r') ++p;
        return std::string(b, p);
    }
    bool number(float& v) {
        const char* keep = p;
        const std::string w = next();
        if (w.empty()) { p = keep; return false; }
        char* e = nullptr;
        v = std::strtof(w.c_str(), &e);
        if (*e || !std::isfinite(v)) { p = keep; return false; }
        return true;
    }
    bool vec(Vec3& v) { return number(v.x) && number(v.y) && number(v.z); }
    bool line() {
        while (*p && *p != '\n') ++p;
        if (!*p) return false;
        ++p;
        return *p != 0;
    }
};

bool readShape(Words& w, const std::string& kind, PropShape& s) {
    auto turn = [&]() {
        float v;
        if (!w.number(v)) { s.q = Quat::identity(); return true; }
        s.q.x = v;
        if (!w.number(s.q.y) || !w.number(s.q.z) || !w.number(s.q.w)) return false;
        if (s.q.x * s.q.x + s.q.y * s.q.y + s.q.z * s.q.z + s.q.w * s.q.w < 1.0e-6f) return false;
        s.q = normalize(s.q);
        return true;
    };
    if (kind == "box") { s.kind = PropShapeKind::Box; return w.vec(s.c) && w.vec(s.half) && s.half.x > 0.0f && s.half.y > 0.0f && s.half.z > 0.0f && turn(); }
    if (kind == "sphere") { s.kind = PropShapeKind::Sphere; return w.vec(s.c) && w.number(s.radius) && s.radius > 0.0f; }
    if (kind == "capsule") {
        s.kind = PropShapeKind::Capsule;
        s.half = Vec3();
        return w.vec(s.c) && w.number(s.radius) && w.number(s.half.y) && s.radius > 0.0f && s.half.y >= 0.0f && turn();
    }
    if (kind == "hull") {
        s.kind = PropShapeKind::Hull;
        float n = 0.0f;
        if (!w.number(n) || n < 4.0f || n > 64.0f || n != std::floor(n)) return false;
        s.points.resize((size_t)n);
        s.c = Vec3();
        for (Vec3& p : s.points) { if (!w.vec(p)) return false; s.c += p; }
        s.c *= 1.0f / n;
        for (Vec3& p : s.points) p -= s.c;
        return true;
    }
    return false;
}

void put(std::string& s, const char* f, ...) {
    char b[256];
    va_list a;
    va_start(a, f);
    vsnprintf(b, sizeof b, f, a);
    va_end(a);
    s += b;
}
void putV(std::string& s, const Vec3& v) { put(s, " %.9g %.9g %.9g", v.x, v.y, v.z); }

void putShape(std::string& s, const PropShape& h) {
    const bool turnedToo = std::fabs(h.q.w) < 0.9999999f;
    switch (h.kind) {
    case PropShapeKind::Box: s += " box"; putV(s, h.c); putV(s, h.half); break;
    case PropShapeKind::Sphere: s += " sphere"; putV(s, h.c); put(s, " %.9g", h.radius); return;
    case PropShapeKind::Capsule: s += " capsule"; putV(s, h.c); put(s, " %.9g %.9g", h.radius, h.half.y); break;
    case PropShapeKind::Hull:
        put(s, " hull %d", (int)h.points.size());
        // To the micrometre, so that text read and written again is the same text.
        for (const Vec3& p : h.points) { const Vec3 v = h.c + rotate(h.q, p); put(s, " %.6f %.6f %.6f", v.x + 0.0f, v.y + 0.0f, v.z + 0.0f); }
        return;
    }
    if (turnedToo) put(s, " %.9g %.9g %.9g %.9g", h.q.x, h.q.y, h.q.z, h.q.w);
}

} // namespace

bool propRead(const char* text, PropDef& out, std::string* error) {
    out = PropDef();
    Words w(text);
    int line = 1;
    auto fail = [&](const char* why) {
        if (error) { *error = "line " + std::to_string(line) + ": " + why; }
        return false;
    };
    // The heading may follow comments and blank lines.
    std::string k = w.next();
    while (k.empty() && w.line()) { ++line; k = w.next(); }
    float ver = 0.0f;
    if (k != "phys_break" || !w.number(ver) || ver != 1.0f) return fail("not phys_break 1");
    PhysMat mat = PhysMat::Wood;
    std::vector<int> ids;
    auto pieceOf = [&](const std::string& s) {
        for (size_t i = 0; i < ids.size(); ++i) if (std::to_string(ids[i]) == s) return (int)i;
        return -2;
    };
    while (w.line()) {
        ++line;
        k = w.next();
        if (k.empty()) continue;
        if (k == "prop") { out.name = w.next(); if (out.name.empty()) return fail("a prop wants a name"); }
        else if (k == "material") {
            const int m = physMaterialIndex(w.next().c_str());
            if (m < 0) return fail("no such material");
            mat = (PhysMat)m;
        }
        else if (k == "hollow") { if (!w.number(out.hollow) || out.hollow < 0.0f || out.hollow >= 1.0f) return fail("hollow wants 0..1"); }
        else if (k == "leak") { if (!w.number(out.leak) || out.leak < 0.0f) return fail("leak wants m^2"); }
        else if (k == "shell") {
            PropShape s;
            if (!readShape(w, w.next(), s)) return fail("bad shape");
            out.shell.push_back(s);
        }
        else if (k == "piece") {
            PropPiece p;
            p.material = mat;
            float id = 0.0f;
            if (!w.number(id) || id != std::floor(id) || std::fabs(id) > 1.0e6f) return fail("a piece wants a whole number");
            if (pieceOf(std::to_string((int)id)) >= 0) return fail("two pieces with one number");
            p.name = w.next();
            PropShape s;
            if (!readShape(w, w.next(), s)) return fail("bad shape");
            p.shapes.push_back(s);
            for (std::string o = w.next(); !o.empty(); o = w.next()) {
                if (o == "mass") {
                    p.mass = 0.0f;
                    if (!w.number(p.mass) ? w.next() != "auto" : p.mass <= 0.0f) return fail("mass wants kg or auto");
                } else if (o == "material") {
                    const int m = physMaterialIndex(w.next().c_str());
                    if (m < 0) return fail("no such material");
                    p.material = (PhysMat)m;
                } else if (o == "laminated") p.laminated = true;
                else return fail("unknown word after a piece");
            }
            ids.push_back((int)id);
            out.pieces.push_back(p);
        }
        else if (k == "shape") {           // one more shape of a piece already there
            const int p = pieceOf(w.next());
            PropShape s;
            if (p < 0 || !readShape(w, w.next(), s)) return fail("bad shape");
            out.pieces[(size_t)p].shapes.push_back(s);
        }
        else if (k == "bond") {
            PropBond b;
            const std::string a = w.next(), c = w.next();
            b.a = pieceOf(a);
            b.b = c == "ground" ? -1 : pieceOf(c);
            if (b.a < 0 || b.b < -1 || b.a == b.b) return fail("a bond to a piece that is not there");
            for (std::string o = w.next(); !o.empty(); o = w.next()) {
                bool ok = true;
                if (o == "at") ok = w.vec(b.at);
                else if (o == "normal") { ok = w.vec(b.normal); b.normal = normalizeSafe(b.normal, Vec3(0, 1, 0)); }
                else if (o == "area") ok = w.number(b.area) && b.area > 0.0f;
                else if (o == "strength") ok = w.number(b.energy) && b.energy >= 0.0f;
                else if (o == "tension") ok = w.number(b.tension) && b.tension >= 0.0f;
                else if (o == "shear") ok = w.number(b.shear) && b.shear >= 0.0f;
                else if (o == "moment") ok = w.number(b.moment) && b.moment >= 0.0f;
                else if (o == "hangs") b.hangs = true;
                else ok = false;
                if (!ok) return fail("a bond wants at, normal, area, strength, tension, shear, moment, hangs");
            }
            out.bonds.push_back(b);
        }
        else return fail("unknown word");
        if (!w.next().empty()) return fail("something more after the end of the line");
    }
    if (out.pieces.empty()) return fail("no pieces");
    return true;
}

// Words in the text end at a blank.
static std::string word(std::string s) {
    for (char& c : s) if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '#') c = '_';
    return s;
}

std::string propWrite(const PropDef& d) {
    for (const PropPiece& p : d.pieces) if (p.shapes.empty()) return std::string();
    std::string s = "phys_break 1\n";
    if (!d.name.empty()) s += "prop " + word(d.name) + "\n";
    if (d.hollow > 0.0f) put(s, "hollow %.9g\n", d.hollow);
    if (d.leak > 0.0f) put(s, "leak %.9g\n", d.leak);
    for (const PropShape& h : d.shell) { s += "shell"; putShape(s, h); s += "\n"; }
    PhysMat mat = PhysMat::Count;
    for (size_t i = 0; i < d.pieces.size(); ++i) {
        const PropPiece& p = d.pieces[i];
        if (p.material != mat) { mat = p.material; s += std::string("material ") + physMaterial(mat).name + "\n"; }
        put(s, "piece %d ", (int)i);
        s += p.name.empty() ? "-" : word(p.name);
        putShape(s, p.shapes[0]);
        if (p.mass > 0.0f) put(s, " mass %.9g", p.mass); else s += " mass auto";
        if (p.laminated) s += " laminated";
        s += "\n";
        for (size_t k = 1; k < p.shapes.size(); ++k) { put(s, "shape %d", (int)i); putShape(s, p.shapes[k]); s += "\n"; }
    }
    for (const PropBond& b : d.bonds) {
        put(s, "bond %d ", b.a);
        if (b.b < 0) s += "ground"; else put(s, "%d", b.b);
        s += " at"; putV(s, b.at);
        s += " normal"; putV(s, b.normal);
        put(s, " area %.9g strength %.9g", b.area, b.energy);
        if (b.tension > 0.0f) put(s, " tension %.9g", b.tension);
        if (b.shear > 0.0f) put(s, " shear %.9g", b.shear);
        if (b.moment > 0.0f) put(s, " moment %.9g", b.moment);
        if (b.hangs) s += " hangs";
        s += "\n";
    }
    return s;
}

// How far a point is outside a shape's box (0 inside).
static float outside(const PropShape& s, const Vec3& p) {
    Vec3 c, h; Quat q;
    propShapeBox(s, c, q, h);
    const Vec3 l = rotate(conjugate(q), p - c);
    return length(Vec3(std::max(std::fabs(l.x) - h.x, 0.0f), std::max(std::fabs(l.y) - h.y, 0.0f), std::max(std::fabs(l.z) - h.z, 0.0f)));
}

int propCheck(const PropDef& d, std::vector<std::string>* said, float meshVolume) {
    int bad = 0;
    auto say = [&](const char* f, ...) {
        ++bad;
        if (!said) return;
        char b[256];
        va_list a;
        va_start(a, f);
        vsnprintf(b, sizeof b, f, a);
        va_end(a);
        said->push_back(b);
    };
    const int n = (int)d.pieces.size();
    if (!n) say("no pieces");
    for (int i = 0; i < n; ++i)
        for (const PropShape& s : d.pieces[(size_t)i].shapes) {
            float sum = s.c.x + s.c.y + s.c.z + s.half.x + s.half.y + s.half.z + s.radius + s.q.x + s.q.y + s.q.z + s.q.w + d.pieces[(size_t)i].mass;
            for (const Vec3& p : s.points) sum += p.x + p.y + p.z;
            if (!std::isfinite(sum)) { say("piece %d (%s) has a number that is none", i, d.pieces[(size_t)i].name.c_str()); return bad; }
        }
    float volume = 0.0f;
    for (int i = 0; i < n; ++i) {
        const PropPiece& p = d.pieces[(size_t)i];
        float v = 0.0f;
        for (const PropShape& s : p.shapes) v += propShapeVolume(s);
        volume += v;
        if (v <= 1.0e-8f) { say("piece %d (%s) has no volume", i, p.name.c_str()); continue; }
        if (p.mass > 0.0f) {
            // Shapes stand for solid stuff, or for the outside of a hollow thing.
            const float solid = v * physMaterial(p.material).density, thin = solid * (1.0f - d.hollow);
            if (std::fabs(p.mass / solid - 1.0f) > 0.10f && std::fabs(p.mass / thin - 1.0f) > 0.10f)
                say("piece %d (%s) weighs %.2f kg, its material says %.2f", i, p.name.c_str(), p.mass, d.hollow > 0.0f ? thin : solid);
        }
    }
    if (meshVolume > 0.0f && std::fabs(volume / meshVolume - 1.0f) > 0.03f)
        say("the pieces fill %.4f m^3, the mesh %.4f", volume, meshVolume);

    std::vector<int> up((size_t)n + 1);           // [n] is the ground
    for (int i = 0; i <= n; ++i) up[(size_t)i] = i;
    auto root = [&](int i) { while (up[(size_t)i] != i) i = up[(size_t)i]; return i; };
    bool grounded = false;
    for (size_t k = 0; k < d.bonds.size(); ++k) {
        const PropBond& b = d.bonds[k];
        if (b.a < 0 || b.a >= n || b.b < -1 || b.b >= n || b.a == b.b) { say("bond %d joins nothing", (int)k); continue; }
        if (b.area <= 0.0f || std::fabs(length(b.normal) - 1.0f) > 1.0e-3f) say("bond %d has no area or no direction", (int)k);
        for (int e : { b.a, b.b }) {
            if (e < 0) continue;
            float far = 1e9f;
            for (const PropShape& s : d.pieces[(size_t)e].shapes) far = std::min(far, outside(s, b.at));
            if (far > 0.02f) say("bond %d is %.0f mm off piece %d (%s)", (int)k, 1000.0f * far, e, d.pieces[(size_t)e].name.c_str());
        }
        grounded |= b.b < 0;
        up[(size_t)root(b.a)] = root(b.b < 0 ? n : b.b);
    }
    for (int i = 1; i < n; ++i)
        if (root(i) != root(0)) { say("piece %d (%s) is not joined to the rest", i, d.pieces[(size_t)i].name.c_str()); break; }
    if (grounded && n && root(0) != root(n)) say("nothing leads from piece 0 to the ground");

    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) {
            float deep = 0.0f;
            for (const PropShape& a : d.pieces[(size_t)i].shapes)
                for (const PropShape& b : d.pieces[(size_t)j].shapes) {
                    Vec3 ca, ha, cb, hb, m, pa[4], pb[4];
                    Quat qa, qb;
                    propShapeBox(a, ca, qa, ha);
                    propShapeBox(b, cb, qb, hb);
                    if (length(ca - cb) > length(ha) + length(hb)) continue;
                    const int k = collideBoxBox(boxPose(ca, qa, ha), boxPose(cb, qb, hb), 0.0f, m, pa, pb);
                    for (int q = 0; q < k; ++q) deep = std::max(deep, -dot(pa[q] - pb[q], m));
                }
            if (deep > 0.005f) say("pieces %d and %d (%s, %s) are %.0f mm inside each other", i, j, d.pieces[(size_t)i].name.c_str(), d.pieces[(size_t)j].name.c_str(), 1000.0f * deep);
        }
    return bad;
}

// -------------------------------------------------------- built in code -----
namespace {

// What a fixing holds, taken to where it lets go. Round figures from timber and
// anchor tables, means and not design values: a design value is what nothing
// must ever fail at, and here things fail.
struct Hold { float tension, shear, moment, energy; bool hangs; };

// n smooth wire nails, d mm thick, in softwood. A 3 mm nail pulls out at about
// 700 N and tears through sideways at 1.5 kN; it bends long before that, so
// the board turns on it and hangs.
Hold nails(int n, float d) {
    const float t = 230.0f * d * (float)n, s = 500.0f * d * (float)n;
    return { t, s, t * 0.03f, 4.0f * d * (float)n, true };
}
// Mortar takes a third of its thickness in tension of what the brick would.
Hold mortar(float area) { return { 2.5e5f * area, 4.0e5f * area, 0.0f, 20.0f * area, false }; }

struct Kit {
    PropDef d;
    explicit Kit(const char* name) { d.name = name; }
    int box(const char* name, const Vec3& lo, const Vec3& hi, PhysMat m) {
        PropPiece p;
        p.name = name;
        p.material = m;
        PropShape s;
        s.c = (lo + hi) * 0.5f;
        s.half = (hi - lo) * 0.5f;
        p.shapes.push_back(s);
        d.pieces.push_back(p);
        return (int)d.pieces.size() - 1;
    }
    void more(int piece, const Vec3& lo, const Vec3& hi) {
        PropShape s;
        s.c = (lo + hi) * 0.5f;
        s.half = (hi - lo) * 0.5f;
        d.pieces[(size_t)piece].shapes.push_back(s);
    }
    void shell(const Vec3& lo, const Vec3& hi) {
        PropShape s;
        s.c = (lo + hi) * 0.5f;
        s.half = (hi - lo) * 0.5f;
        d.shell.push_back(s);
    }
    // Where two straight boxes stand face to face: the middle and the size of
    // the patch they share, the way from b into a. False if they do not meet.
    static bool patch(const PropShape& a, const PropShape& b, Vec3& at, Vec3& n, float& area) {
        const float ca[3] = { a.c.x, a.c.y, a.c.z }, cb[3] = { b.c.x, b.c.y, b.c.z };
        const float ha[3] = { a.half.x, a.half.y, a.half.z }, hb[3] = { b.half.x, b.half.y, b.half.z };
        int k = 0;
        float best = -1e9f;
        for (int i = 0; i < 3; ++i) {
            const float gap = std::fabs(ca[i] - cb[i]) - ha[i] - hb[i];
            if (gap > best) { best = gap; k = i; }
        }
        if (std::fabs(best) > 0.003f) return false;
        float p[3], m[3] = { 0, 0, 0 };
        area = 1.0f;
        for (int i = 0; i < 3; ++i) {
            const float lo = std::max(ca[i] - ha[i], cb[i] - hb[i]), hi = std::min(ca[i] + ha[i], cb[i] + hb[i]);
            p[i] = 0.5f * (lo + hi);
            if (i != k) area *= hi - lo;
        }
        m[k] = ca[k] > cb[k] ? 1.0f : -1.0f;
        at = Vec3(p[0], p[1], p[2]);
        n = Vec3(m[0], m[1], m[2]);
        return area > 1.0e-6f;
    }
    void hold(PropBond& b, const Hold& h) {
        b.tension = h.tension; b.shear = h.shear; b.moment = h.moment; b.energy = h.energy; b.hangs = h.hangs;
    }
    void join(int a, int b, const Hold& h) {
        PropBond e;
        e.a = a; e.b = b;
        for (const PropShape& sa : d.pieces[(size_t)a].shapes)
            for (const PropShape& sb : d.pieces[(size_t)b].shapes)
                if (patch(sa, sb, e.at, e.normal, e.area)) { hold(e, h); d.bonds.push_back(e); return; }
    }
    void mortarAll(int from) {                    // every pair of bricks that touch
        for (int i = from; i < (int)d.pieces.size(); ++i)
            for (int j = i + 1; j < (int)d.pieces.size(); ++j) {
                PropBond e;
                e.a = j; e.b = i;
                if (!patch(d.pieces[(size_t)j].shapes[0], d.pieces[(size_t)i].shapes[0], e.at, e.normal, e.area)) continue;
                // The upright joints are half filled in any wall but a textbook's.
                hold(e, mortar(std::fabs(e.normal.y) > 0.5f ? e.area : 0.5f * e.area));
                d.bonds.push_back(e);
            }
    }
    void ground(int a, const Vec3& at, const Vec3& n, float area, const Hold& h) {
        PropBond e;
        e.a = a; e.b = -1; e.at = at; e.normal = n; e.area = area;
        hold(e, h);
        d.bonds.push_back(e);
    }
};

// 60 x 50 x 50 cm, 16 mm planks on 40 mm corner battens: 14 kg empty.
PropDef crate() {
    Kit k("crate");
    const float X = 0.30f, Y = 0.50f, Z = 0.25f, t = 0.016f, b = 0.04f;
    int post[4];
    for (int i = 0; i < 4; ++i) {
        const float sx = i & 1 ? 1.0f : -1.0f, sz = i & 2 ? 1.0f : -1.0f;
        const float x0 = sx * (X - t), x1 = sx * (X - t - b), z0 = sz * (Z - t), z1 = sz * (Z - t - b);
        post[i] = k.box("batten", Vec3(std::min(x0, x1), t, std::min(z0, z1)), Vec3(std::max(x0, x1), Y - t, std::max(z0, z1)), PhysMat::Plank);
    }
    const Hold two = nails(2, 2.5f);
    const float gap = 0.004f, h = (Y - 2.0f * t) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        const float y0 = t + h * (float)i + 0.5f * gap, y1 = t + h * (float)(i + 1) - 0.5f * gap;
        for (float s : { -1.0f, 1.0f }) {
            const int a = k.box("side", Vec3(-X, y0, std::min(s * Z, s * (Z - t))), Vec3(X, y1, std::max(s * Z, s * (Z - t))), PhysMat::Plank);
            const int c = k.box("end", Vec3(std::min(s * X, s * (X - t)), y0, -Z + t), Vec3(std::max(s * X, s * (X - t)), y1, Z - t), PhysMat::Plank);
            const int zi = s > 0.0f ? 2 : 0, xi = s > 0.0f ? 1 : 0;
            k.join(a, post[zi], two); k.join(a, post[zi + 1], two);
            k.join(c, post[xi], two); k.join(c, post[xi + 2], two);
        }
    }
    const float w = 2.0f * Z / 4.0f;
    for (int i = 0; i < 4; ++i)
        for (int up = 0; up < 2; ++up) {
            const float z0 = -Z + w * (float)i + 0.5f * gap, z1 = -Z + w * (float)(i + 1) - 0.5f * gap;
            const int a = k.box(up ? "lid" : "floor", Vec3(-X, up ? Y - t : 0.0f, z0), Vec3(X, up ? Y : t, z1), PhysMat::Plank);
            // The outer ones into the battens, all of them into the end boards.
            if (i == 0 || i == 3) { k.join(a, post[i == 0 ? 0 : 2], two); k.join(a, post[i == 0 ? 1 : 3], two); }
            for (int p = 4; p < 20; ++p)
                if (k.d.pieces[(size_t)p].name == "end") k.join(a, p, nails(1, 2.5f));
        }
    k.d.hollow = 0.82f;
    k.shell(Vec3(-X, 0.0f, -Z), Vec3(X, Y, Z));
    return k.d;
}

// Close boarded: 10 x 10 posts every 2.4 m, three rails, 14 cm boards, 1.8 m.
// A post 60 cm deep in packed earth: 3 kN m tips it (the post itself would
// take 6), and it goes through half a radian of earth doing so.
const Hold kPost = { 3000.0f, 12000.0f, 3000.0f, 1500.0f, false };

PropDef fence(const char* name, int bays) {
    Kit k(name);
    const float span = 2.4f, x0 = -0.5f * span * (float)bays, t = 0.05f;
    std::vector<int> post;
    for (int i = 0; i <= bays; ++i) {
        const float x = x0 + span * (float)i;
        post.push_back(k.box("post", Vec3(x - t, 0.0f, -t), Vec3(x + t, 1.9f, t), PhysMat::Wood));
        k.ground(post.back(), Vec3(x, 0.0f, 0.0f), Vec3(0, 1, 0), 0.01f, kPost);
    }
    for (int i = 0; i < bays; ++i) {
        int rail[3];
        const float a = x0 + span * (float)i, b = a + span;
        for (int r = 0; r < 3; ++r) {
            const float y = 0.25f + 0.70f * (float)r;
            rail[r] = k.box("rail", Vec3(a + (i ? 0.002f : -t), y - 0.045f, t), Vec3(b - (i + 1 < bays ? 0.002f : -t), y + 0.045f, t + 0.038f), PhysMat::Plank);
            k.join(rail[r], post[(size_t)i], nails(2, 4.0f));
            k.join(rail[r], post[(size_t)i + 1], nails(2, 4.0f));
        }
        for (int p = 0; p < 15; ++p) {
            const float x = a + 0.08f + 0.16f * (float)p;
            const int board = k.box("board", Vec3(x - 0.07f, 0.05f, t + 0.038f), Vec3(x + 0.07f, 1.80f, t + 0.057f), PhysMat::Plank);
            for (int r : rail) k.join(board, r, nails(2, 3.0f));
        }
    }
    return k.d;
}

// The low white one: 1 m, 7 cm pickets, posts every 1.8 m.
PropDef picketFence() {
    Kit k("picket_fence");
    int post[2], rail[2];
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 0.9f : -0.9f;
        post[i] = k.box("post", Vec3(x - 0.045f, 0.0f, -0.045f), Vec3(x + 0.045f, 1.0f, 0.045f), PhysMat::Wood);
        k.ground(post[i], Vec3(x, 0.0f, 0.0f), Vec3(0, 1, 0), 0.0081f, { 1800.0f, 8000.0f, 1500.0f, 700.0f, false });
    }
    for (int r = 0; r < 2; ++r) {
        const float y = r ? 0.72f : 0.25f;
        rail[r] = k.box("rail", Vec3(-0.945f, y - 0.035f, 0.045f), Vec3(0.945f, y + 0.035f, 0.075f), PhysMat::Plank);
        k.join(rail[r], post[0], nails(2, 3.5f));
        k.join(rail[r], post[1], nails(2, 3.5f));
    }
    for (int p = 0; p < 13; ++p) {
        const float x = -0.84f + 0.14f * (float)p, z = 0.075f, t = 0.018f, w = 0.035f;
        // pointed: a hull of ten corners
        PropPiece b;
        b.name = "picket";
        b.material = PhysMat::Plank;
        PropShape s;
        s.kind = PropShapeKind::Hull;
        s.c = Vec3(x, 0.52f, z + 0.5f * t);
        for (float sz : { -0.5f, 0.5f }) {
            s.points.push_back(Vec3(-w, -0.46f, sz * t));
            s.points.push_back(Vec3(w, -0.46f, sz * t));
            s.points.push_back(Vec3(w, 0.41f, sz * t));
            s.points.push_back(Vec3(0.0f, 0.46f, sz * t));
            s.points.push_back(Vec3(-w, 0.41f, sz * t));
        }
        b.shapes.push_back(s);
        k.d.pieces.push_back(b);
        for (int r = 0; r < 2; ++r) {
            PropBond e;
            e.a = (int)k.d.pieces.size() - 1; e.b = rail[r];
            e.at = Vec3(x, r ? 0.72f : 0.25f, z);
            e.normal = Vec3(0, 0, 1);
            e.area = 0.07f * 0.07f;
            k.hold(e, nails(2, 2.5f));
            k.d.bonds.push_back(e);
        }
    }
    return k.d;
}

// 1.8 m, three cast iron legs bolted to the paving, 35 mm hardwood slats.
PropDef bench() {
    Kit k("bench");
    const Hold bolt = { 5000.0f, 8000.0f, 160.0f, 60.0f, true };          // M8 through the slat, washer pulls in
    const Hold anchor = { 6000.0f, 7000.0f, 300.0f, 80.0f, false };       // one M10 anchor under each foot
    int leg[3];
    for (int i = 0; i < 3; ++i) {
        const float x = -0.80f + 0.80f * (float)i, w = 0.015f;
        leg[i] = k.box("leg", Vec3(x - w, 0.0f, -0.22f), Vec3(x + w, 0.82f, -0.17f), PhysMat::Iron);     // back upright
        k.more(leg[i], Vec3(x - w, 0.36f, -0.17f), Vec3(x + w, 0.41f, 0.22f));                          // under the seat
        k.more(leg[i], Vec3(x - w, 0.0f, 0.17f), Vec3(x + w, 0.36f, 0.22f));                            // front leg
        for (float z : { -0.195f, 0.195f }) k.ground(leg[i], Vec3(x, 0.0f, z), Vec3(0, 1, 0), 0.0015f, anchor);
    }
    for (int s = 0; s < 4; ++s) {
        const float z = -0.115f + 0.10f * (float)s;
        const int a = k.box("slat", Vec3(-0.90f, 0.41f, z - 0.045f), Vec3(0.90f, 0.445f, z + 0.045f), PhysMat::Wood);
        for (int l : leg) k.join(a, l, bolt);
    }
    for (int s = 0; s < 3; ++s) {
        const float y = 0.54f + 0.115f * (float)s;
        const int a = k.box("slat", Vec3(-0.90f, y - 0.045f, -0.17f), Vec3(0.90f, y + 0.045f, -0.135f), PhysMat::Wood);
        for (int l : leg) k.join(a, l, bolt);
    }
    return k.d;
}

const Hold kDowel = { 1500.0f, 2500.0f, 60.0f, 15.0f, false };    // a glued 8 mm dowel or two

PropDef chair() {
    Kit k("chair");
    const float r = 0.0175f;
    int leg[4];
    for (int i = 0; i < 4; ++i) {
        const float x = i & 1 ? 0.19f : -0.19f, z = i & 2 ? 0.19f : -0.2275f;
        const bool back = !(i & 2);
        leg[i] = k.box("leg", Vec3(x - r, 0.0f, z - r), Vec3(x + r, back ? 0.90f : 0.44f, z + r), PhysMat::Wood);
    }
    const int seat = k.box("seat", Vec3(-0.21f, 0.44f, -0.21f), Vec3(0.21f, 0.46f, 0.21f), PhysMat::Wood);
    k.join(seat, leg[2], kDowel); k.join(seat, leg[3], kDowel);
    k.join(seat, leg[0], kDowel); k.join(seat, leg[1], kDowel);
    const int front = k.box("apron", Vec3(-0.1725f, 0.38f, 0.18f), Vec3(0.1725f, 0.44f, 0.20f), PhysMat::Wood);
    const int rear = k.box("apron", Vec3(-0.1725f, 0.38f, -0.2375f), Vec3(0.1725f, 0.44f, -0.2175f), PhysMat::Wood);
    k.join(front, leg[2], kDowel); k.join(front, leg[3], kDowel);
    k.join(rear, leg[0], kDowel); k.join(rear, leg[1], kDowel);
    for (int s = 0; s < 2; ++s) {
        const float x = s ? 0.19f : -0.19f;
        const int side = k.box("apron", Vec3(x - 0.01f, 0.38f, -0.21f), Vec3(x + 0.01f, 0.44f, 0.1725f), PhysMat::Wood);
        k.join(side, leg[s], kDowel); k.join(side, leg[s + 2], kDowel);
    }
    for (float y : { 0.66f, 0.82f }) {
        const int a = k.box("back", Vec3(-0.1725f, y - 0.035f, -0.2365f), Vec3(0.1725f, y + 0.035f, -0.2185f), PhysMat::Wood);
        k.join(a, leg[0], kDowel); k.join(a, leg[1], kDowel);
    }
    return k.d;
}

PropDef table() {
    Kit k("table");
    const Hold bolt = { 3000.0f, 5000.0f, 180.0f, 40.0f, false };
    int leg[4];
    for (int i = 0; i < 4; ++i) {
        const float x = i & 1 ? 0.55f : -0.55f, z = i & 2 ? 0.325f : -0.325f;
        leg[i] = k.box("leg", Vec3(x - 0.03f, 0.0f, z - 0.03f), Vec3(x + 0.03f, 0.715f, z + 0.03f), PhysMat::Wood);
    }
    const int top = k.box("top", Vec3(-0.60f, 0.715f, -0.375f), Vec3(0.60f, 0.74f, 0.375f), PhysMat::Wood);
    for (int l : leg) k.join(top, l, bolt);
    for (int s = 0; s < 2; ++s) {
        const float z = s ? 0.325f : -0.325f, x = s ? 0.55f : -0.55f;
        const int a = k.box("apron", Vec3(-0.52f, 0.625f, z - 0.01f), Vec3(0.52f, 0.715f, z + 0.01f), PhysMat::Wood);
        const int b = k.box("apron", Vec3(x - 0.01f, 0.625f, -0.295f), Vec3(x + 0.01f, 0.715f, 0.295f), PhysMat::Wood);
        k.join(a, leg[s * 2], bolt); k.join(a, leg[s * 2 + 1], bolt);
        k.join(b, leg[s], bolt); k.join(b, leg[s + 2], bolt);
        k.join(top, a, kDowel); k.join(top, b, kDowel);
    }
    return k.d;
}

// 90 x 204 cm, stiles and rails with two thin panels, on three hinges and a
// latch. The hinges turn at a touch; it is the latch that keeps it shut, and
// with the latch gone the door swings.
PropDef door() {
    Kit k("door");
    const Hold tenon = { 4000.0f, 6000.0f, 260.0f, 40.0f, false }, groove = { 1600.0f, 2600.0f, 40.0f, 8.0f, false };
    const float t = 0.02f;
    const int left = k.box("stile", Vec3(-0.45f, 0.01f, -t), Vec3(-0.35f, 2.05f, t), PhysMat::Wood);
    const int right = k.box("stile", Vec3(0.35f, 0.01f, -t), Vec3(0.45f, 2.05f, t), PhysMat::Wood);
    const int bottom = k.box("rail", Vec3(-0.35f, 0.01f, -t), Vec3(0.35f, 0.21f, t), PhysMat::Wood);
    const int lock = k.box("rail", Vec3(-0.35f, 0.93f, -t), Vec3(0.35f, 1.08f, t), PhysMat::Wood);
    const int top = k.box("rail", Vec3(-0.35f, 1.95f, -t), Vec3(0.35f, 2.05f, t), PhysMat::Wood);
    for (int r : { bottom, lock, top }) { k.join(r, left, tenon); k.join(r, right, tenon); }
    const int low = k.box("panel", Vec3(-0.35f, 0.21f, -0.006f), Vec3(0.35f, 0.93f, 0.006f), PhysMat::Plank);
    const int high = k.box("panel", Vec3(-0.35f, 1.08f, -0.006f), Vec3(0.35f, 1.95f, 0.006f), PhysMat::Plank);
    for (int o : { left, right, bottom, lock }) k.join(low, o, groove);
    for (int o : { left, right, lock, top }) k.join(high, o, groove);
    for (float y : { 0.25f, 1.02f, 1.80f })
        k.ground(left, Vec3(-0.45f, y, 0.0f), Vec3(1, 0, 0), 0.002f, { 2600.0f, 4500.0f, 6.0f, 30.0f, true });
    k.ground(right, Vec3(0.45f, 1.0f, 0.0f), Vec3(-1, 0, 0), 0.001f, { 1500.0f, 2600.0f, 160.0f, 30.0f, false });
    return k.d;
}

// 40 x 30 x 30 cm of 5 mm board, taped: half a kilo.
PropDef cardboardBox() {
    Kit k("cardboard_box");
    const float X = 0.20f, Y = 0.30f, Z = 0.15f, t = 0.005f;
    const Hold fold = { 150.0f, 220.0f, 2.0f, 3.0f, true };
    const int lo = k.box("flap", Vec3(-X, 0.0f, -Z), Vec3(X, t, Z), PhysMat::Cardboard);
    const int hi = k.box("flap", Vec3(-X, Y - t, -Z), Vec3(X, Y, Z), PhysMat::Cardboard);
    int side[4];
    side[0] = k.box("side", Vec3(-X, t, -Z), Vec3(X, Y - t, -Z + t), PhysMat::Cardboard);
    side[1] = k.box("side", Vec3(-X, t, Z - t), Vec3(X, Y - t, Z), PhysMat::Cardboard);
    side[2] = k.box("side", Vec3(-X, t, -Z + t), Vec3(-X + t, Y - t, Z - t), PhysMat::Cardboard);
    side[3] = k.box("side", Vec3(X - t, t, -Z + t), Vec3(X, Y - t, Z - t), PhysMat::Cardboard);
    for (int s : side) { k.join(s, lo, fold); k.join(hi, s, fold); }
    for (int a : { 0, 1 }) for (int b : { 2, 3 }) k.join(side[b], side[a], fold);
    k.d.hollow = 0.90f;
    k.shell(Vec3(-X, 0.0f, -Z), Vec3(X, Y, Z));
    return k.d;
}

// The red and white one from road works, empty: a metre long, 10 kg of
// polyethylene blown thin.
PropDef plasticBarrier() {
    Kit k("plastic_barrier");
    const int a = k.box("barrier", Vec3(-0.50f, 0.0f, -0.22f), Vec3(0.50f, 0.20f, 0.22f), PhysMat::Plastic);
    k.more(a, Vec3(-0.50f, 0.20f, -0.11f), Vec3(0.50f, 0.80f, 0.11f));
    k.d.pieces[0].mass = 10.0f;
    k.d.hollow = 1.0f - 10.0f / (0.220f * physMaterial(PhysMat::Plastic).density);
    return k.d;
}

// Common bricks, 25 x 12 x 6.5 cm in 1 cm joints, half a brick thick: 1.56 m
// long and twelve courses, 0.9 m, high. The mortar goes with the bricks.
PropDef brickWall() {
    Kit k("brick_wall");
    const float w = 0.26f, h = 0.075f, z = 0.06f, x0 = -0.78f;
    for (int c = 0; c < 12; ++c) {
        const bool odd = c & 1;
        for (int i = 0; i < (odd ? 7 : 6); ++i) {
            const float a = x0 + (odd ? (float)i - 0.5f : (float)i) * w, b = a + w;
            k.box("brick", Vec3(std::max(a, x0), h * (float)c, -z), Vec3(std::min(b, -x0), h * (float)(c + 1), z), PhysMat::Brick);
        }
    }
    k.mortarAll(0);
    for (int i = 0; i < 6; ++i)
        k.ground(i, Vec3(x0 + w * ((float)i + 0.5f), 0.0f, 0.0f), Vec3(0, 1, 0), w * 2.0f * z, mortar(w * 2.0f * z));
    return k.d;
}

// A foundation block, the kind put across a road: 238 x 58 x 60 cm, 2 t.
PropDef concreteBlock() {
    Kit k("concrete_block");
    k.box("block", Vec3(-1.19f, 0.0f, -0.30f), Vec3(1.19f, 0.58f, 0.30f), PhysMat::Concrete);
    return k.d;
}

// The EUR pallet, 1200 x 800 x 144 mm, 22 to 25 kg.
PropDef pallet() {
    Kit k("pallet");
    const Hold n = nails(3, 3.0f);
    const float wz[3] = { 0.100f, 0.145f, 0.100f }, cz[3] = { -0.350f, 0.0f, 0.350f }, cx[3] = { -0.5275f, 0.0f, 0.5275f };
    int skid[3], str[3], blk[3][3];
    for (int r = 0; r < 3; ++r) skid[r] = k.box("skid", Vec3(-0.6f, 0.0f, cz[r] - 0.5f * wz[r]), Vec3(0.6f, 0.022f, cz[r] + 0.5f * wz[r]), PhysMat::Plank);
    for (int c = 0; c < 3; ++c)
        for (int r = 0; r < 3; ++r) {
            blk[c][r] = k.box("block", Vec3(cx[c] - 0.0725f, 0.022f, cz[r] - 0.5f * wz[r]), Vec3(cx[c] + 0.0725f, 0.100f, cz[r] + 0.5f * wz[r]), PhysMat::Plank);
            k.join(blk[c][r], skid[r], n);
        }
    for (int c = 0; c < 3; ++c) {
        str[c] = k.box("stringer", Vec3(cx[c] - 0.0725f, 0.100f, -0.40f), Vec3(cx[c] + 0.0725f, 0.122f, 0.40f), PhysMat::Plank);
        for (int r = 0; r < 3; ++r) k.join(str[c], blk[c][r], n);
    }
    const float tz[5] = { -0.3275f, -0.1625f, 0.0f, 0.1625f, 0.3275f }, tw[5] = { 0.145f, 0.100f, 0.145f, 0.100f, 0.145f };
    for (int b = 0; b < 5; ++b) {
        const int a = k.box("board", Vec3(-0.6f, 0.122f, tz[b] - 0.5f * tw[b]), Vec3(0.6f, 0.144f, tz[b] + 0.5f * tw[b]), PhysMat::Plank);
        for (int c = 0; c < 3; ++c) k.join(a, str[c], n);
    }
    k.d.hollow = 0.67f;
    k.shell(Vec3(-0.6f, 0.0f, -0.4f), Vec3(0.6f, 0.144f, 0.4f));
    return k.d;
}

// A 90 x 110 cm pane in a wooden frame fixed to the wall round it. Plain and
// tempered 4 mm; laminated 3 + 3 with the film between, as a windscreen.
PropDef window(const char* name, PhysMat glass, bool laminated) {
    Kit k(name);
    const float X = 0.45f, Y0 = 0.90f, Y1 = 2.00f, f = 0.05f, d = 0.03f, t = laminated ? 0.0033f : 0.002f;
    const Hold bead = { 500.0f, 900.0f, 4.0f, 2.0f, false }, screw = { 6000.0f, 6000.0f, 300.0f, 60.0f, false };
    int side[4];
    side[0] = k.box("frame", Vec3(-X - f, Y0 - f, -d), Vec3(X + f, Y0, d), PhysMat::Wood);
    side[1] = k.box("frame", Vec3(-X - f, Y1, -d), Vec3(X + f, Y1 + f, d), PhysMat::Wood);
    side[2] = k.box("frame", Vec3(-X - f, Y0, -d), Vec3(-X, Y1, d), PhysMat::Wood);
    side[3] = k.box("frame", Vec3(X, Y0, -d), Vec3(X + f, Y1, d), PhysMat::Wood);
    const int pane = k.box("pane", Vec3(-X, Y0, -t), Vec3(X, Y1, t), glass);
    k.d.pieces[(size_t)pane].laminated = laminated;
    for (int s = 0; s < 4; ++s) {
        k.join(pane, side[s], bead);
        const Vec3 c = k.d.pieces[(size_t)side[s]].shapes[0].c, h = k.d.pieces[(size_t)side[s]].shapes[0].half;
        const Vec3 out = s == 0 ? Vec3(0, -1, 0) : s == 1 ? Vec3(0, 1, 0) : s == 2 ? Vec3(-1, 0, 0) : Vec3(1, 0, 0);
        const Vec3 along = s < 2 ? Vec3(0.35f, 0, 0) : Vec3(0, 0.35f, 0);
        for (float e : { -1.0f, 1.0f }) k.ground(side[s], c + out * h + along * e, -out, 0.004f, screw);
    }
    k.join(side[2], side[0], kDowel); k.join(side[3], side[0], kDowel);
    k.join(side[1], side[2], kDowel); k.join(side[1], side[3], kDowel);
    return k.d;
}

} // namespace

const std::vector<const char*>& propNames() {
    static const std::vector<const char*> n = {
        "crate", "fence_bay", "fence_run", "picket_fence", "bench", "chair", "table", "door", "cardboard_box",
        "plastic_barrier", "brick_wall", "concrete_block", "pallet", "window", "window_tempered", "window_laminated"
    };
    return n;
}

PropDef propBuild(const char* name) {
    const std::string s = name;
    if (s == "crate") return crate();
    if (s == "fence_bay") return fence("fence_bay", 1);
    if (s == "fence_run") return fence("fence_run", 10);
    if (s == "picket_fence") return picketFence();
    if (s == "bench") return bench();
    if (s == "chair") return chair();
    if (s == "table") return table();
    if (s == "door") return door();
    if (s == "cardboard_box") return cardboardBox();
    if (s == "plastic_barrier") return plasticBarrier();
    if (s == "brick_wall") return brickWall();
    if (s == "concrete_block") return concreteBlock();
    if (s == "pallet") return pallet();
    if (s == "window") return window("window", PhysMat::Glass, false);
    if (s == "window_tempered") return window("window_tempered", PhysMat::TemperedGlass, false);
    if (s == "window_laminated") return window("window_laminated", PhysMat::Glass, true);
    return PropDef();
}

} // namespace pm
