// NyCarsKit.cpp - outlines, triangles and shading for the car bodies.
#include "NyCarsKit.h"
#include "NyStreetKit.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
namespace nycars {

float along(const Line& l, float z) {
    if (l.empty()) return 0;
    if (z >= l.front().z) return l.front().y;
    if (z <= l.back().z) return l.back().y;
    size_t i = 0;
    while (z < l[i + 1].z) ++i;
    // Hermite with flat tangents at every turn: a shoulder line must not overshoot where it bends.
    auto slope = [&](size_t k) { return (l[k + 1].y - l[k].y) / std::min(l[k + 1].z - l[k].z, -1e-4f); };
    auto tangent = [&](size_t k) {
        if (k == 0) return slope(0);
        if (k + 1 == l.size()) return slope(k - 1);
        const float a = slope(k - 1), b = slope(k);
        return a * b <= 0 ? 0.0f : 2 * a * b / (a + b);
    };
    const float h = l[i + 1].z - l[i].z, t = (z - l[i].z) / h, t2 = t * t, t3 = t2 * t;
    return l[i].y * (2 * t3 - 3 * t2 + 1) + h * tangent(i) * (t3 - 2 * t2 + t) + l[i + 1].y * (3 * t2 - 2 * t3) + h * tangent(i + 1) * (t3 - t2);
}

// =============================== outlines ====================================
float Loop::side(float z) const {
    if (host) return host->side(z) - in;
    const float mid = .5f * (front + rear), a = zF(), b = zR();
    const float t = z > mid ? clampf((z - mid) / (a - mid), 0, 1.3f) : clampf((mid - z) / (mid - b), 0, 1.3f);
    float w = half * (1 - (z > mid ? taperF : taperR) * std::pow(t, 2.3f));
    auto hip = [&](float axle) { const float d = (z - axle) / .46f; return std::exp(-d * d); };
    if (hipF != 0) w += hipF * hip(axleF);
    if (hipR != 0) w += hipR * hip(axleR);
    return w;
}
Vec3 Loop::at(float u) const {
    u = clampf(u, 0, 5);
    const bool back = u > 2.5f;
    const float zs = back ? zR() : zF(), xs = side(zs);
    const float cx = back ? crx : cfx, cz = back ? crz : cfz, bow = back ? bowR : bowF, away = back ? -1.0f : 1.0f;
    const float v = back ? 5 - u : u;
    if (v <= 1) return Vec3(v * (xs - cx), 0, zs + away * (cz + bow * (1 - v * v)));
    if (v <= 2) { const float a = (2 - v) * HALF_PI; return Vec3(xs - cx * (1 - std::cos(a)), 0, zs + away * cz * std::sin(a)); }
    const float z = lerpf(zF(), zR(), u - 2);
    return Vec3(side(z), 0, z);
}
Vec3 Loop::normal(float u) const {
    if (u < 1e-3f) return Vec3(0, 0, 1);
    if (u > 5 - 1e-3f) return Vec3(0, 0, -1);
    const Vec3 d = at(u + .02f) - at(u - .02f);          // clockwise from above: outside is on the left of it
    return normalizeSafe(Vec3(-d.z, 0, d.x), Vec3(1, 0, 0));
}
float Loop::uz(float z) const { return 2 + clampf((z - zF()) / (zR() - zF()), 0, 1); }
float Loop::ux(float x, bool rear_) const {
    const float xs = side(rear_ ? zR() : zF()), cx = rear_ ? crx : cfx;
    const float v = x <= xs - cx ? x / (xs - cx) : 2 - std::acos(clampf(1 - (xs - x) / cx, 0, 1)) / HALF_PI;
    return rear_ ? 5 - v : v;
}

// ============================== triangles ====================================
static void push(SimpleMeshData& to, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col) {
    Vec3 n = cross(b - a, c - a);
    const float size = length(n);
    if (size < 2e-7f) return;
    const bool turn = dot(n, out) < 0;
    n = n * ((turn ? -1.0f : 1.0f) / size);
    const uint32_t at = (uint32_t)to.verts.size();
    SimpleVertex v;
    v.nrm = n;
    v.col = col;
    for (const Vec3* p : { &a, turn ? &c : &b, turn ? &b : &c }) { v.pos = *p; to.verts.push_back(v); }
    to.idx.insert(to.idx.end(), { at, at + 1, at + 2 });
}
static Vec3 other(const Vec3& p) { return Vec3(-p.x, p.y, p.z); }

void Build::tri(SimpleMeshData& to, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col) {
    push(to, out, a, b, c, col);
    if (both) push(to, other(out), other(a), other(b), other(c), col);
}
void Build::quad(SimpleMeshData& to, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    // Along the shorter diagonal: a long thin cell on a round corner folds the right way.
    if (lengthSq(c - a) <= lengthSq(d - b)) { tri(to, out, a, b, c, col); tri(to, out, a, c, d, col); }
    else { tri(to, out, a, b, d, col); tri(to, out, b, c, d, col); }
}
void Build::box(SimpleMeshData& to, const Vec3& c, const Vec3& h, const Vec3& col, float tilt) {
    const Vec3 X(h.x, 0, 0), Y(0, h.y * std::cos(tilt), -h.y * std::sin(tilt)), Z(0, h.z * std::sin(tilt), h.z * std::cos(tilt));
    auto side = [&](const Vec3& o, const Vec3& u, const Vec3& v) { quad(to, o, c + o - u - v, c + o + u - v, c + o + u + v, c + o - u + v, col); };
    side(X, Y, Z); side(-X, Y, Z); side(Y, X, Z); side(-Y, X, Z); side(Z, X, Y); side(-Z, X, Y);
}
static void axes(const Vec3& axis, Vec3& x, Vec3& y) {
    x = normalizeSafe(cross(std::fabs(axis.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), axis), Vec3(1, 0, 0));
    y = cross(axis, x);
}
void Build::rod(SimpleMeshData& to, const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides) {
    Vec3 x, y;
    axes(normalizeSafe(b - a, Vec3(0, 1, 0)), x, y);
    for (int i = 0; i < sides; ++i) {
        const float s0 = TWO_PI * (float)i / (float)sides, s1 = TWO_PI * (float)(i + 1) / (float)sides;
        const Vec3 p = (x * std::cos(s0) + y * std::sin(s0)) * r, q = (x * std::cos(s1) + y * std::sin(s1)) * r;
        quad(to, p + q, a + p, a + q, b + q, b + p, col);
        if (r > .012f) { tri(to, a - b, a, a + p, a + q, col); tri(to, b - a, b, b + p, b + q, col); }
    }
}
void Build::disc(SimpleMeshData& to, const Vec3& c, const Vec3& axis, float r, float dome, const Vec3& col, int sides) {
    Vec3 x, y;
    axes(axis, x, y);
    for (int i = 0; i < sides; ++i) {
        const float s0 = TWO_PI * (float)i / (float)sides, s1 = TWO_PI * (float)(i + 1) / (float)sides;
        const Vec3 p = x * std::cos(s0) + y * std::sin(s0), q = x * std::cos(s1) + y * std::sin(s1);
        if (dome == 0 || lod) { tri(to, axis, c + axis * dome, c + p * r, c + q * r, col); continue; }
        const Vec3 up = axis * (dome * .72f);
        quad(to, axis, c + p * r, c + q * r, c + q * (.62f * r) + up, c + p * (.62f * r) + up, col);
        tri(to, axis, c + axis * dome, c + p * (.62f * r) + up, c + q * (.62f * r) + up, col);
    }
}
void Build::ringOf(SimpleMeshData& to, const Vec3& c, const Vec3& axis, float r0, float r1, float deep, const Vec3& col, int sides) {
    Vec3 x, y;
    axes(axis, x, y);
    for (int i = 0; i < sides; ++i) {
        const float s0 = TWO_PI * (float)i / (float)sides, s1 = TWO_PI * (float)(i + 1) / (float)sides;
        const Vec3 p = x * std::cos(s0) + y * std::sin(s0), q = x * std::cos(s1) + y * std::sin(s1);
        quad(to, axis, c + p * r0, c + q * r0, c + q * r1, c + p * r1, col);
        if (deep > 0) quad(to, p + q, c + p * r1, c + q * r1, c + q * r1 - axis * deep, c + p * r1 - axis * deep, col);
    }
}
void Build::letters(const char* text, const Vec3& at, const Vec3& right, const Vec3& up, float high, const Vec3& col) {
    NyPart part;
    NyDetail none;
    nystreet::Kit k(part, none, nystreet::Frame());
    k.text(m.trim, text, at, right, up, high, col);
}

// =============================== shading =====================================
void smooth(SimpleMeshData& m, float crease) {
    const size_t n = m.idx.size();
    if (!n) return;
    auto cell = [](const Vec3& p) {
        const int64_t x = std::lround(p.x * 4096), y = std::lround(p.y * 4096), z = std::lround(p.z * 4096);
        return (uint64_t)(((x + 100000) << 42) ^ ((y + 100000) << 21) ^ (z + 100000));
    };
    // Corners by place: a list threaded through `next`.
    std::unordered_map<uint64_t, int> head;
    head.reserve(n);
    std::vector<int> next(n, -1);
    std::vector<Vec3> face(n / 3), turned(n);
    std::vector<uint64_t> key(n);
    for (size_t t = 0; t < n / 3; ++t) {
        const Vec3 &a = m.verts[m.idx[3 * t]].pos, &b = m.verts[m.idx[3 * t + 1]].pos, &c = m.verts[m.idx[3 * t + 2]].pos;
        face[t] = cross(b - a, c - a);                   // its length is the weight
    }
    for (size_t i = 0; i < n; ++i) {
        key[i] = cell(m.verts[m.idx[i]].pos);
        auto it = head.find(key[i]);
        next[i] = it == head.end() ? -1 : it->second;
        head[key[i]] = (int)i;
    }
    const float limit = std::cos(crease);
    for (size_t i = 0; i < n; ++i) {
        const Vec3 own = normalize(face[i / 3]);
        Vec3 sum;
        for (int j = head[key[i]]; j >= 0; j = next[(size_t)j]) {
            const Vec3& f = face[(size_t)j / 3];
            if (dot(f, own) > limit * length(f)) sum = sum + f;
        }
        turned[i] = normalizeSafe(sum, own);
    }
    // Corners that came out the same become one vertex.
    SimpleMeshData out;
    out.idx.reserve(n);
    std::unordered_map<uint64_t, std::vector<uint32_t>> made;
    made.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        SimpleVertex v = m.verts[m.idx[i]];
        v.nrm = turned[i];
        std::vector<uint32_t>& here = made[key[i]];
        int found = -1;
        for (uint32_t k : here)
            if (dot(out.verts[k].nrm, v.nrm) > .9998f && lengthSq(out.verts[k].col - v.col) < 1e-6f) { found = (int)k; break; }
        if (found < 0) {
            const Vec3 t = normalizeSafe(cross(std::fabs(v.nrm.y) > .8f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), v.nrm), Vec3(1, 0, 0)), b = cross(v.nrm, t);
            v.uv[0] = dot(v.pos, t); v.uv[1] = dot(v.pos, b);
            v.tan[0] = (int8_t)std::lround(t.x * 127); v.tan[1] = (int8_t)std::lround(t.y * 127); v.tan[2] = (int8_t)std::lround(t.z * 127); v.tan[3] = 127;
            found = (int)out.verts.size();
            out.verts.push_back(v);
            here.push_back((uint32_t)found);
        }
        out.idx.push_back((uint32_t)found);
    }
    m = std::move(out);
}

void append(SimpleMeshData& to, const SimpleMeshData& from) {
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    to.idx.reserve(to.idx.size() + from.idx.size());
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}

} // namespace nycars
} // namespace pm
