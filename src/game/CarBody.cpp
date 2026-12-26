// The fleet's bodies are read from files: a test that links this links the reader.
//@src src\render\Gltf.cpp
//@src src\render\Jpeg.cpp
//@src src\render\Png.cpp
//@src src\render\Json.cpp
#include "CarBody.h"
#include "CarCockpit.h"
#include "../render/Gltf.h"
#include "../render/MeshOrient.h"
#include "../vehicle/Locators.h"
#include <cmath>
#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <utility>

namespace pm {

// ======================== procedural car geometry ===========================
// A car is a handful of cross sections lofted along its length, the same trick
// the character body uses over its skeleton. Sections are given in fractions of
// the spec sheet, so every CarKind gets its own silhouette for free: the van is
// tall because its `bodyHeight` is tall, not because it has its own mesh.
namespace {

struct Section {
    float t;        // -1 at the tail, +1 at the nose
    float halfW;    // fraction of bodyWidth / 2
    float y0, y1;   // bottom and top, fraction of bodyHeight
    float square;   // 2 = ellipse, 8 = nearly a box
};

// Superellipse point: one dial between a round tube and a hard edged box.
Vec3 superPoint(float theta, float ax, float ay, float n) {
    const float c = std::cos(theta), s = std::sin(theta);
    const float e = 2.0f / std::max(n, 0.5f);
    return Vec3(signf(c) * std::pow(std::fabs(c), e) * ax,
                signf(s) * std::pow(std::fabs(s), e) * ay, 0.0f);
}

const int kRing = 20;

// The renderer's convention (src/render/MeshOrient.h): a front facing
// triangle's geometric cross product points OUT of the solid, along its normal.
// Rather than hand winding every quad of a lofted hull, each triangle is
// emitted against the outward direction at its own centroid and flipped if it
// came out wrong - which also hands us the outward normal to accumulate.
// (Before 2026-12-03 this emitted the opposite winding, and every car was drawn
// from the inside.)
void emitTri(SimpleMeshData& out, uint32_t a, uint32_t b, uint32_t c, const Vec3& outward) {
    const Vec3 pa = out.verts[a].pos, pb = out.verts[b].pos, pc = out.verts[c].pos;
    const Vec3 g = cross(pb - pa, pc - pa);
    // Only what has no area at all: the strokes of a small legend are half a square
    // millimetre, and at 1.0e-12 every letter under a millimetre a pixel was dropped.
    if (lengthSq(g) < 1.0e-17f) return;
    const bool flip = dot(g, outward) < 0.0f;
    const Vec3 n = normalize(flip ? g * -1.0f : g);
    if (flip) std::swap(b, c);
    out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
    out.verts[a].nrm += n; out.verts[b].nrm += n; out.verts[c].nrm += n;
}

// A tube swept along an arc, which is both a fender arch and a steering wheel
// rim. The arc lies in the plane of (u, v) around `center`; the cross section
// is an ellipse, wide along `axis` and thin radially, so one call produces a
// flat fender lip or a round rim depending on the two half sizes.
void sweepArc(const Vec3& center, const Vec3& axis, const Vec3& u, const Vec3& v,
              float radius, float a0, float a1, int steps,
              float halfAxial, float halfRadial, const Vec3& color,
              SimpleMeshData& out) {
    const int kTube = 8;
    const bool closed = std::fabs((a1 - a0) - TWO_PI) < 1.0e-3f;
    const int rings = closed ? steps : steps + 1;
    const uint32_t base = (uint32_t)out.verts.size();

    for (int i = 0; i < rings; ++i) {
        const float th = lerpf(a0, a1, (float)i / (float)steps);
        const Vec3 r = u * std::cos(th) + v * std::sin(th);
        const Vec3 c = center + r * radius;
        for (int j = 0; j < kTube; ++j) {
            const float ps = TWO_PI * (float)j / (float)kTube;
            SimpleVertex vtx;
            vtx.pos = c + axis * (std::cos(ps) * halfAxial) + r * (std::sin(ps) * halfRadial);
            vtx.col = color;
            vtx.uv[0] = th * radius;
            vtx.uv[1] = ps * halfRadial;
            out.verts.push_back(vtx);
        }
    }

    const int spans = closed ? steps : steps;
    for (int i = 0; i < spans; ++i) {
        const uint32_t r0 = base + (uint32_t)((i % rings) * kTube);
        const uint32_t r1 = base + (uint32_t)(((i + 1) % rings) * kTube);
        for (int j = 0; j < kTube; ++j) {
            const uint32_t jn = (uint32_t)((j + 1) % kTube);
            const uint32_t a = r0 + (uint32_t)j, b = r0 + jn, c = r1 + jn, d = r1 + (uint32_t)j;
            const Vec3 mid = (out.verts[a].pos + out.verts[c].pos) * 0.5f;
            const float th = lerpf(a0, a1, ((float)i + 0.5f) / (float)steps);
            const Vec3 spine = center + (u * std::cos(th) + v * std::sin(th)) * radius;
            const Vec3 outward = normalizeSafe(mid - spine, axis);
            emitTri(out, a, b, c, outward);
            emitTri(out, a, c, d, outward);
        }
    }

    if (!closed) {          // cap both ends or the tube shows its backfaces
        for (int end = 0; end < 2; ++end) {
            const uint32_t r = base + (uint32_t)((end ? rings - 1 : 0) * kTube);
            const float th = end ? a1 : a0;
            const Vec3 tang = (u * -std::sin(th) + v * std::cos(th));
            const Vec3 outward = end ? tang : tang * -1.0f;
            for (int j = 1; j + 1 < kTube; ++j)
                emitTri(out, r, r + (uint32_t)j, r + (uint32_t)j + 1, outward);
        }
    }
}

void loftSections(const Section* sec, int count, float halfLen, float width, float height,
                  float yShift, const Vec3& colLow, const Vec3& colHigh,
                  bool capEnds, SimpleMeshData& out) {
    const uint32_t base = (uint32_t)out.verts.size();

    for (int i = 0; i < count; ++i) {
        const float ax = sec[i].halfW * width * 0.5f;
        const float ay = (sec[i].y1 - sec[i].y0) * height * 0.5f;
        const float cy = (sec[i].y1 + sec[i].y0) * height * 0.5f + yShift;
        const float z = sec[i].t * halfLen;
        for (int j = 0; j < kRing; ++j) {
            const float th = TWO_PI * (float)j / (float)kRing;
            const Vec3 p = superPoint(th, ax, ay, sec[i].square);
            SimpleVertex v;
            v.pos = Vec3(p.x, cy + p.y, z);
            v.nrm = Vec3(0, 0, 0);                       // accumulated below
            v.col = lerp(colLow, colHigh, saturate((p.y / std::max(ay, 0.01f)) * 0.5f + 0.5f));
            v.uv[0] = (float)j / (float)kRing * (ax + ay) * 4.0f;   // metres around
            v.uv[1] = z;
            out.verts.push_back(v);
        }
    }

    for (int i = 0; i + 1 < count; ++i) {
        const uint32_t r0 = base + (uint32_t)(i * kRing);
        const uint32_t r1 = r0 + kRing;
        for (int j = 0; j < kRing; ++j) {
            const int jn = (j + 1) % kRing;
            const uint32_t a = r0 + j, b = r0 + jn, c = r1 + jn, d = r1 + j;
            // Outward at the middle of the quad: away from the body's own axis.
            Vec3 mid = (out.verts[a].pos + out.verts[c].pos) * 0.5f;
            const float cy = (sec[i].y1 + sec[i].y0 + sec[i + 1].y1 + sec[i + 1].y0) *
                             0.25f * height + yShift;
            const Vec3 outward = normalizeSafe(Vec3(mid.x, mid.y - cy, 0.0f), Vec3(0, 1, 0));
            emitTri(out, a, b, c, outward);
            emitTri(out, a, c, d, outward);
        }
    }

    if (capEnds) {
        for (int end = 0; end < 2; ++end) {
            const int i = end ? count - 1 : 0;
            const uint32_t r = base + (uint32_t)(i * kRing);
            const Vec3 outward(0, 0, end ? 1.0f : -1.0f);
            // Fan from the first ring vertex - the sections are convex, so a
            // fan is watertight and there is nothing to triangulate around.
            for (int j = 1; j + 1 < kRing; ++j)
                emitTri(out, r, r + (uint32_t)j, r + (uint32_t)j + 1, outward);
        }
    }
}

// Tangents are only filled once the normals are final: they have to be
// perpendicular to them or the detail maps shear.
void finishMesh(SimpleMeshData& out, size_t from) {
    for (size_t i = from; i < out.verts.size(); ++i) {
        SimpleVertex& v = out.verts[i];
        v.nrm = normalizeSafe(v.nrm, Vec3(0, 1, 0));
        Vec3 t = cross(Vec3(0, 1, 0), v.nrm);
        if (lengthSq(t) < 1.0e-6f) t = Vec3(1, 0, 0);
        t = normalize(t);
        v.tan[0] = (int8_t)clampf(t.x * 127.0f, -127.0f, 127.0f);
        v.tan[1] = (int8_t)clampf(t.y * 127.0f, -127.0f, 127.0f);
        v.tan[2] = (int8_t)clampf(t.z * 127.0f, -127.0f, 127.0f);
        v.tan[3] = 127;
    }
}

// An axis aligned box in some local frame - spokes, hub, and anything else too
// small to deserve a loft.
void addBox(SimpleMeshData& out, const Vec3& c, const Vec3& h, const Quat& rot,
            const Vec3& color) {
    struct Face { Vec3 n, u, v; };
    const Face faces[6] = {
        { Vec3(0, 0,-1), Vec3(-1, 0, 0), Vec3(0, 1, 0) },
        { Vec3(0, 0, 1), Vec3( 1, 0, 0), Vec3(0, 1, 0) },
        { Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 1, 0) },
        { Vec3( 1, 0, 0), Vec3(0, 0,-1), Vec3(0, 1, 0) },
        { Vec3(0, 1, 0), Vec3( 1, 0, 0), Vec3(0, 0, 1) },
        { Vec3(0,-1, 0), Vec3( 1, 0, 0), Vec3(0, 0,-1) },
    };
    for (int f = 0; f < 6; ++f) {
        const Vec3 fc = faces[f].n * h, uu = faces[f].u * h, vv = faces[f].v * h;
        const uint32_t base = (uint32_t)out.verts.size();
        const Vec3 corner[4] = { fc - uu - vv, fc + uu - vv, fc + uu + vv, fc - uu + vv };
        for (int k = 0; k < 4; ++k) {
            SimpleVertex v;
            v.pos = c + rotate(rot, corner[k]);
            v.col = color;
            v.uv[0] = dot(corner[k], faces[f].u);
            v.uv[1] = dot(corner[k], faces[f].v);
            out.verts.push_back(v);
        }
        const Vec3 outward = rotate(rot, faces[f].n);
        emitTri(out, base, base + 1, base + 2, outward);
        emitTri(out, base, base + 2, base + 3, outward);
    }
}

void addSphere(SimpleMeshData& out, const Vec3& c, float r, const Vec3& color,
               int slices = 12, int stacks = 8) {
    const uint32_t base = (uint32_t)out.verts.size();
    for (int i = 0; i <= stacks; ++i) {
        const float v = (float)i / (float)stacks;
        const float ph = v * PI;
        const float ys = std::cos(ph), rs = std::sin(ph);
        for (int j = 0; j <= slices; ++j) {
            const float u = (float)j / (float)slices;
            const float th = u * TWO_PI;
            SimpleVertex vtx;
            vtx.pos = c + Vec3(std::cos(th) * rs, ys, std::sin(th) * rs) * r;
            vtx.col = color;
            vtx.uv[0] = u * r * TWO_PI;
            vtx.uv[1] = v * r * PI;
            out.verts.push_back(vtx);
        }
    }
    const int stride = slices + 1;
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            const uint32_t a = base + (uint32_t)(i * stride + j);
            const uint32_t b = a + 1;
            const uint32_t d = a + (uint32_t)stride;
            const uint32_t c2 = d + 1;
            const Vec3 mid = (out.verts[a].pos + out.verts[c2].pos) * 0.5f;
            const Vec3 outward = normalizeSafe(mid - c, Vec3(0, 1, 0));
            emitTri(out, a, b, c2, outward);
            emitTri(out, a, c2, d, outward);
        }
    }
}

void addCyl(SimpleMeshData& out, const Vec3& a, const Vec3& b, float r,
            const Vec3& color, int segs = 10) {
    const Vec3 axis = b - a;
    const float h = length(axis);
    if (h < 1.0e-5f) return;
    const Vec3 n = axis * (1.0f / h);
    Vec3 u = cross(n, Vec3(0, 1, 0));
    if (lengthSq(u) < 1.0e-6f) u = cross(n, Vec3(1, 0, 0));
    u = normalize(u);
    const Vec3 v = cross(n, u);
    const uint32_t base = (uint32_t)out.verts.size();
    for (int end = 0; end < 2; ++end) {
        const Vec3 c = end ? b : a;
        for (int j = 0; j < segs; ++j) {
            const float th = TWO_PI * (float)j / (float)segs;
            SimpleVertex vtx;
            vtx.pos = c + (u * std::cos(th) + v * std::sin(th)) * r;
            vtx.col = color;
            vtx.uv[0] = th * r;
            vtx.uv[1] = end ? h : 0.0f;
            out.verts.push_back(vtx);
        }
    }
    for (int j = 0; j < segs; ++j) {
        const uint32_t jn = (uint32_t)((j + 1) % segs);
        const uint32_t p0 = base + (uint32_t)j, p1 = base + jn;
        const uint32_t p2 = base + (uint32_t)segs + jn, p3 = base + (uint32_t)segs + (uint32_t)j;
        const float th = TWO_PI * ((float)j + 0.5f) / (float)segs;
        const Vec3 outward = u * std::cos(th) + v * std::sin(th);
        emitTri(out, p0, p1, p2, outward);
        emitTri(out, p0, p2, p3, outward);
    }
}

const Vec3 kChrome(0.78f, 0.80f, 0.84f);
const Vec3 kCream(0.90f, 0.88f, 0.82f);

Vec3 creamOf(const Vec3& paint) {
    return lerp(kCream, paint, 0.08f);
}

void paintTwoTone(SimpleMeshData& d, size_t from, const Vec3& top, const Vec3& side,
                  float yShift, float height) {
    // Hoods on a 50s coupe sit low, so a belt cut painted them cream. Anything
    // facing up, or sitting above the belt, is the roof colour.
    const float belt = yShift + height * 0.42f;
    for (size_t i = from; i < d.verts.size(); ++i) {
        SimpleVertex& v = d.verts[i];
        const bool deck = v.nrm.y > 0.22f && v.pos.y > yShift + height * 0.20f;
        const bool high = v.pos.y > belt;
        v.col = (deck || high) ? top : side;
    }
}

// --------------------------------------------------------- the surfaces ----
// The body, and the greenhouse that sits on it. The beltline constants are
// shared with the damage model (see kGlassBelt in VehicleDamage.cpp): the glass
// is a patch of THIS surface, so both have to agree on where it starts.
const float kBelt = 0.70f;

const int kBodySections = 10;
const int kCabinSections = 5;

// Filled into the caller's storage rather than handed back as a pointer to
// something static: two cars of different kinds are built one after the other,
// and a shared buffer would have the second one silently reshape the first.
void bodySections(Section* out, float clearance) {
    const float clear = clearance;
    // 1950s American coupe: tall tail fins, wide boxy flanks, a long hood and
    // a rounded chrome mouth. y1 is the belt; the greenhouse sits on top.
    const Section src[kBodySections] = {
        { -1.00f, 0.48f, clear + 0.26f, 0.80f, 4.0f },
        { -0.90f, 0.86f, clear + 0.06f, 0.82f, 5.5f },
        { -0.74f, 0.96f, clear,         0.74f, 7.5f },
        { -0.46f, 0.98f, clear,         kBelt, 8.5f },
        { -0.08f, 0.99f, clear,         kBelt, 8.8f },
        {  0.26f, 0.99f, clear,         kBelt, 8.8f },
        {  0.54f, 0.98f, clear,         0.68f, 8.2f },
        {  0.76f, 0.96f, clear + 0.01f, 0.62f, 7.5f },
        {  0.92f, 0.90f, clear + 0.04f, 0.56f, 7.0f },
        {  1.00f, 0.78f, clear + 0.08f, 0.50f, 6.5f },
    };
    for (int i = 0; i < kBodySections; ++i) out[i] = src[i];
}

void cabinSections(Section* out) {
    const Section cabin[kCabinSections] = {
        { -0.68f, 0.80f, 0.68f, 0.72f, 4.0f },
        { -0.46f, 0.90f, 0.68f, 1.00f, 4.5f },
        { -0.06f, 0.92f, 0.68f, 1.04f, 5.0f },
        {  0.24f, 0.88f, 0.68f, 0.99f, 4.5f },
        {  0.48f, 0.72f, 0.68f, 0.74f, 4.0f },
    };
    for (int i = 0; i < kCabinSections; ++i) out[i] = cabin[i];
}

// ------------------------------------------------------------- patches -----
// A point on a lofted surface at an arbitrary z, by interpolating the sections
// either side of it. This is what lets a panel be cut out of the shell at a
// place where no section happens to sit.
struct Surface {
    Section sec[kBodySections];
    int   count = 0;
    float halfLen = 1.0f, width = 1.0f, height = 1.0f, yShift = 0.0f;

    void at(float z, float& ax, float& ay, float& cy, float& square) const {
        const float t = clampf(z / std::max(halfLen, 1.0e-3f), sec[0].t, sec[count - 1].t);
        int i = 0;
        while (i + 2 < count && sec[i + 1].t < t) ++i;
        const float span = std::max(sec[i + 1].t - sec[i].t, 1.0e-4f);
        const float f = saturate((t - sec[i].t) / span);
        const float hw = lerpf(sec[i].halfW, sec[i + 1].halfW, f);
        const float y0 = lerpf(sec[i].y0, sec[i + 1].y0, f);
        const float y1 = lerpf(sec[i].y1, sec[i + 1].y1, f);
        ax = hw * width * 0.5f;
        ay = (y1 - y0) * height * 0.5f;
        cy = (y1 + y0) * height * 0.5f + yShift;
        square = lerpf(sec[i].square, sec[i + 1].square, f);
    }

    Vec3 point(float z, float theta, float offset) const {
        float ax, ay, cy, sq4;
        at(z, ax, ay, cy, sq4);
        const Vec3 p = superPoint(theta, ax, ay, sq4);
        const Vec3 n = normalizeSafe(Vec3(p.x / std::max(ax * ax, 1.0e-4f),
                                          p.y / std::max(ay * ay, 1.0e-4f), 0.0f),
                                     Vec3(0, 1, 0));
        return Vec3(p.x, cy + p.y, z) + n * offset;
    }
    Vec3 normalAt(float z, float theta) const {
        const Vec3 a = point(z, theta, 0.0f);
        const Vec3 b = point(z, theta, 1.0f);
        return normalizeSafe(b - a, Vec3(0, 1, 0));
    }
};

// A panel: a window of the surface in (z, theta), lifted `offset` clear of it
// and given `thickness`, so it has an edge you can see when it hangs open.
void buildPatch(const Surface& surf, float z0, float z1, float th0, float th1,
                float offset, float thickness, int zSteps, int thSteps,
                const Vec3& color, const Vec3& edgeColor, SimpleMeshData& out) {
    const uint32_t base = (uint32_t)out.verts.size();
    const int nz = zSteps + 1, nt = thSteps + 1;

    for (int layer = 0; layer < 2; ++layer) {
        const float off = layer ? offset - thickness : offset;
        for (int i = 0; i < nz; ++i) {
            const float z = lerpf(z0, z1, (float)i / (float)zSteps);
            for (int j = 0; j < nt; ++j) {
                const float th = lerpf(th0, th1, (float)j / (float)thSteps);
                SimpleVertex v;
                v.pos = surf.point(z, th, off);
                v.col = layer ? edgeColor : color;
                v.uv[0] = th * 0.5f * (surf.width + surf.height);
                v.uv[1] = z;
                out.verts.push_back(v);
            }
        }
    }

    const uint32_t inner = base + (uint32_t)(nz * nt);
    for (int i = 0; i + 1 < nz; ++i) {
        for (int j = 0; j + 1 < nt; ++j) {
            const uint32_t a = base + (uint32_t)(i * nt + j);
            const uint32_t b = a + 1, c = a + (uint32_t)nt + 1, d = a + (uint32_t)nt;
            const float zm = lerpf(z0, z1, ((float)i + 0.5f) / (float)zSteps);
            const float tm = lerpf(th0, th1, ((float)j + 0.5f) / (float)thSteps);
            const Vec3 n = surf.normalAt(zm, tm);
            emitTri(out, a, b, c, n);
            emitTri(out, a, c, d, n);

            const uint32_t e = inner + (uint32_t)(i * nt + j);
            emitTri(out, e, e + 1, e + (uint32_t)nt + 1, n * -1.0f);
            emitTri(out, e, e + (uint32_t)nt + 1, e + (uint32_t)nt, n * -1.0f);
        }
    }

    // The four rims, so the panel is a slab and not a sheet of paper.
    for (int i = 0; i + 1 < nz; ++i) {
        for (int side = 0; side < 2; ++side) {
            const int j = side ? nt - 1 : 0;
            const uint32_t a = base + (uint32_t)(i * nt + j);
            const uint32_t b = base + (uint32_t)((i + 1) * nt + j);
            const uint32_t c = inner + (uint32_t)((i + 1) * nt + j);
            const uint32_t d = inner + (uint32_t)(i * nt + j);
            const float tm = side ? th1 : th0;
            const Vec3 tang = surf.point(lerpf(z0, z1, 0.5f), tm + 0.02f, offset) -
                              surf.point(lerpf(z0, z1, 0.5f), tm - 0.02f, offset);
            const Vec3 n = normalizeSafe(tang, Vec3(0, 0, 1)) * (side ? 1.0f : -1.0f);
            emitTri(out, a, b, c, n);
            emitTri(out, a, c, d, n);
        }
    }
    for (int j = 0; j + 1 < nt; ++j) {
        for (int end = 0; end < 2; ++end) {
            const int i = end ? nz - 1 : 0;
            const uint32_t a = base + (uint32_t)(i * nt + j);
            const uint32_t b = a + 1;
            const uint32_t c = inner + (uint32_t)(i * nt + j) + 1;
            const uint32_t d = inner + (uint32_t)(i * nt + j);
            const Vec3 n(0.0f, 0.0f, end ? 1.0f : -1.0f);
            emitTri(out, a, b, c, n);
            emitTri(out, a, c, d, n);
        }
    }
}

// The fender arch: a flattened tube swept over the wheel. The body itself is a
// closed loft with no holes in it, so what makes a car read as a car here is
// not a cut-out but the lip around the wheel - and being part of the body, it
// is built at the wheel's STATIC position and does not move with the travel.
void addArches(const ChassisSpec& s, const Vec3* wheelLocal, const Vec3& paint,
               SimpleMeshData& out) {
    for (int i = 0; i < WheelCount; ++i) {
        sweepArc(wheelLocal[i], Vec3(1, 0, 0), Vec3(0, 0, -1), Vec3(0, 1, 0),
                 s.tyre.radius + 0.062f, -0.22f, PI + 0.22f, 16,
                 s.tyre.width * 0.5f + 0.040f, 0.040f, paint * 0.72f, out);
    }
}

float hullWidth(const ChassisSpec& s) { return s.bodyWidth * 0.94f; }

Surface bodySurface(const ChassisSpec& s) {
    Surface surf;
    bodySections(surf.sec, s.groundClearance / std::max(s.bodyHeight, 0.1f));
    surf.count = kBodySections;
    surf.halfLen = s.bodyLength * 0.5f;
    surf.width = hullWidth(s);
    surf.height = s.bodyHeight;
    surf.yShift = -s.cgHeight;
    return surf;
}

Surface cabinSurface(const ChassisSpec& s) {
    Surface surf;
    cabinSections(surf.sec);
    surf.count = kCabinSections;
    surf.halfLen = s.bodyLength * 0.5f;
    surf.width = hullWidth(s);
    surf.height = s.bodyHeight;
    surf.yShift = -s.cgHeight;
    return surf;
}

} // namespace

// ============================== the shell ===================================
void CarBody::buildShell(const ChassisSpec& s, const Vec3* wheelLocal, const Vec3& paint,
                         SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();

    const Vec3 cream = creamOf(paint);
    const float yShift = -s.cgHeight;
    const float halfLen = s.bodyLength * 0.5f;
    // Collision box includes the wheels. The hull has to sit inside the track
    // or the flanks swallow the tyres and the car reads as a bar of soap.
    const float hullW = hullWidth(s);

    Section body[kBodySections];
    bodySections(body, s.groundClearance / std::max(s.bodyHeight, 0.1f));
    loftSections(body, kBodySections, halfLen, hullW, s.bodyHeight,
                 yShift, cream, paint, true, out);

    // The greenhouse frame. It used to be the glass; now the glass is four
    // panes laid on top of it, and what is left is the roof and the pillars.
    Section cabin[kCabinSections];
    cabinSections(cabin);
    loftSections(cabin, kCabinSections, halfLen, hullW, s.bodyHeight,
                 yShift, paint * 0.85f, paint, true, out);

    addArches(s, wheelLocal, cream, out);
    finishMesh(out, 0);
    paintTwoTone(out, 0, paint, cream, yShift, s.bodyHeight);
}

// ============================== the panels ==================================
void CarBody::buildPanel(const ChassisSpec& s, int panelId, const PanelGeom& g,
                         const Vec3& paint, SimpleMeshData& out, Vec3& pivot) {
    out.verts.clear();
    out.idx.clear();
    pivot = g.pivot;

    const Surface surf = bodySurface(s);
    const float L = s.bodyLength;
    const Vec3 dark = paint * 0.55f;

    switch (panelId) {
    case PanelFrontBumper:
    case PanelRearBumper: {
        // A bar wrapped around the end of the car, cut out of the hull at the
        // height the damage model put it: it follows the nose, it does not sit
        // in front of it in a straight line.
        const bool front = (panelId == PanelFrontBumper);
        const float z = g.center.z;
        const float z0 = front ? z - 0.055f * L : z - 0.030f * L;
        const float z1 = front ? z + 0.030f * L : z + 0.055f * L;
        buildPatch(surf, z0, z1, PI + 1.15f, TWO_PI - 1.15f, 0.018f, 0.062f, 4, 10,
                   kChrome, kChrome * 0.72f, out);
        break;
    }
    case PanelHood:
    case PanelTrunk: {
        // The top of the car over the engine bay / the boot, lifted a
        // centimetre so its shut line reads from any angle.
        const float z0 = g.center.z - g.half.z;
        const float z1 = g.center.z + g.half.z;
        buildPatch(surf, z0, z1, 0.62f, PI - 0.62f, 0.012f, 0.030f, 6, 8,
                   paint, dark, out);
        break;
    }
    case PanelDoorL:
    case PanelDoorR: {
        const bool left = (panelId == PanelDoorL);
        const float z0 = g.center.z - g.half.z;
        const float z1 = g.center.z + g.half.z;
        const float mid = left ? PI : 0.0f;
        buildPatch(surf, z0, z1, mid - 0.72f, mid + 0.72f, 0.012f, 0.035f, 5, 8,
                   paint, dark, out);
        finishMesh(out, 0);
        paintTwoTone(out, 0, paint, creamOf(paint), -s.cgHeight, s.bodyHeight);
        // The handle, which is the one detail that says "door" at a glance.
        const size_t afterSkin = out.verts.size();
        addBox(out, Vec3(g.center.x * 1.03f, g.center.y + 0.11f * s.bodyHeight,
                         g.center.z - 0.02f * L),
               Vec3(0.012f, 0.016f, 0.055f), Quat::identity(), kChrome);
        finishMesh(out, afterSkin);
        return;
    }
    case PanelMirrorL:
    case PanelMirrorR: {
        const float sx = (panelId == PanelMirrorR) ? 1.0f : -1.0f;
        // A stalk into the door frame and a housing on the end of it.
        addBox(out, Vec3(g.center.x - sx * 0.030f, g.center.y, g.center.z),
               Vec3(0.030f, 0.018f, 0.018f), Quat::identity(), dark);
        addBox(out, Vec3(g.center.x + sx * 0.022f, g.center.y + 0.012f, g.center.z),
               Vec3(0.026f, 0.042f, 0.055f), Quat::identity(), paint);
        addBox(out, Vec3(g.center.x + sx * 0.049f, g.center.y + 0.012f, g.center.z),
               Vec3(0.004f, 0.034f, 0.046f), Quat::identity(), Vec3(0.30f, 0.34f, 0.38f));
        break;
    }
    default:
        break;
    }

    finishMesh(out, 0);
}

// =============================== the glass ==================================
void CarBody::buildPane(const ChassisSpec& s, int glassId, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();

    const PaneSpan& span = paneSpan(glassId);
    const Surface surf = cabinSurface(s);
    // Thin, and lifted clear of the frame it sits in: glass is the one part of
    // a car that is obviously proud of the metal around it.
    buildPatch(surf, span.z0 * s.bodyLength, span.z1 * s.bodyLength,
               span.th0, span.th1, 0.016f, 0.008f, 5, 7,
               Vec3(0.10f, 0.12f, 0.15f), Vec3(0.05f, 0.06f, 0.07f), out);
    finishMesh(out, 0);
}

// =============================== the lamps ==================================
void CarBody::buildLamp(const ChassisSpec& s, const LampGeom& g, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    (void)s;

    // Round 1950s buckets: a dark socket and a glass lens sitting in it.
    const Vec3 outward = normalizeSafe(Vec3(0.0f, 0.0f, signf(g.pos.z)), Vec3(0, 0, 1));
    const float r = g.head ? 0.105f : 0.052f;
    addSphere(out, g.pos - outward * (r * 0.35f), r * 1.08f, Vec3(0.08f, 0.08f, 0.09f), 14, 8);
    addSphere(out, g.pos + outward * (r * 0.28f), r * 0.88f,
              lerp(g.color, Vec3(1, 1, 1), 0.40f), 14, 8);
    finishMesh(out, 0);
}

// =============================== the rest ===================================
// One wheel, axle along local X, so the same mesh serves all four corners.
void CarBody::buildWheel(float radius, float width, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    const int segs = 28;
    const float hw = width * 0.5f;
    const Vec3 tread(0.08f, 0.08f, 0.085f);
    const Vec3 wall(0.93f, 0.93f, 0.90f);
    const Vec3 cap = kChrome;

    // tread
    for (int side = 0; side < 2; ++side) {
        for (int j = 0; j < segs; ++j) {
            const float th = TWO_PI * (float)j / (float)segs;
            SimpleVertex v;
            v.pos = Vec3(side ? hw : -hw, std::cos(th) * radius, std::sin(th) * radius);
            v.col = tread;
            v.uv[0] = (float)j / (float)segs * TWO_PI * radius;
            v.uv[1] = v.pos.x;
            out.verts.push_back(v);
        }
    }
    for (int j = 0; j < segs; ++j) {
        const uint32_t jn = (uint32_t)((j + 1) % segs);
        const uint32_t a = (uint32_t)j, b = jn, c = jn + segs, d = (uint32_t)j + segs;
        const float th = TWO_PI * ((float)j + 0.5f) / (float)segs;
        const Vec3 outward(0.0f, std::cos(th), std::sin(th));
        emitTri(out, a, b, c, outward);
        emitTri(out, a, c, d, outward);
    }

    // Whitewall band, then a chrome hubcap. Same mesh on every corner: the
    // inboard face is barely seen, so both sides get the ring.
    for (int side = 0; side < 2; ++side) {
        const float x = side ? hw : -hw;
        const Vec3 outward(side ? 1.0f : -1.0f, 0.0f, 0.0f);
        const uint32_t outer = (uint32_t)out.verts.size();
        for (int j = 0; j < segs; ++j) {
            const float th = TWO_PI * (float)j / (float)segs;
            SimpleVertex v;
            v.pos = Vec3(x, std::cos(th) * radius, std::sin(th) * radius);
            v.col = wall;
            out.verts.push_back(v);
        }
        const uint32_t inner = (uint32_t)out.verts.size();
        for (int j = 0; j < segs; ++j) {
            const float th = TWO_PI * (float)j / (float)segs;
            SimpleVertex v;
            v.pos = Vec3(x * 0.94f, std::cos(th) * radius * 0.70f, std::sin(th) * radius * 0.70f);
            v.col = wall;
            out.verts.push_back(v);
        }
        for (int j = 0; j < segs; ++j) {
            const uint32_t jn = (uint32_t)((j + 1) % segs);
            emitTri(out, outer + (uint32_t)j, outer + jn, inner + jn, outward);
            emitTri(out, outer + (uint32_t)j, inner + jn, inner + (uint32_t)j, outward);
        }

        const uint32_t hub = (uint32_t)out.verts.size();
        SimpleVertex h;
        h.pos = Vec3(x * 1.06f, 0.0f, 0.0f);
        h.col = cap * 1.12f;
        out.verts.push_back(h);
        const uint32_t ring = (uint32_t)out.verts.size();
        for (int j = 0; j < segs; ++j) {
            SimpleVertex v;
            v.pos = out.verts[inner+j].pos;
            v.col = cap;
            v.uv[0] = v.pos.y;
            v.uv[1] = v.pos.z;
            out.verts.push_back(v);
        }
        for (int j = 0; j < segs; ++j)
            emitTri(out, hub, ring + (uint32_t)j, ring + (uint32_t)((j + 1) % segs), outward);
    }

    finishMesh(out, 0);
}

namespace cityCar {
void pad(SimpleMeshData& m, Vec3 p, Vec3 half, float r, Vec3 color, Quat rot);
}
#include "CarTrim.inl"
// The steering wheel, built in its own frame: the rim lies in XY and the axis
// is +Z, so turning it is one rotation about Z and the driver's hands can be
// placed on the rim by angle without any of this knowing where the car is.
void CarBody::buildSteeringWheel(float radius, SimpleMeshData& out, CarKind kind) {
    const auto& style=cockpitStyle(kind);
    out.verts.clear();
    out.idx.clear();
    const auto& cabin=cityCar::trimFor(kind);
    const bool vintage=style.rim==Rim::Wood;
    const bool utility=style.rim==Rim::Truck;
    const bool race=style.rim==Rim::Race||style.rim==Rim::D||style.rim==Rim::Square;
    const Vec3 dark=cabin.grip==cityCar::Cover::Walnut?Vec3(.345f,.139f,.047f):
        cabin.grip==cityCar::Cover::Suede?Vec3(.084f,.085f,.090f):Vec3(.046f,.050f,.057f);
    const Vec3 hubCol=vintage?kChrome:Vec3(.108f,.112f,.122f);

    sweepArc(Vec3(), Vec3(0, 0, 1), Vec3(1, 0, 0), Vec3(0, 1, 0),
             radius, 0.0f, TWO_PI, 80, vintage?.011f:.017f, vintage?.011f:.017f, dark, out);
    const Vec3 seam=race?style.light:kind==CarKind::EV?Vec3(.05f,.52f,.87f):
                    vintage?kChrome:Vec3(.28f,.25f,.21f);
    if(!utility && cabin.grip!=cityCar::Cover::Walnut) for(int i=0;i<72;++i) {
        float a=TWO_PI*i/72;
        Vec3 p=Vec3(std::cos(a),std::sin(a),0)*(radius-(vintage?.007f:.011f));
        addBox(out,p+Vec3(0,0,vintage?.008f:.013f),Vec3(.0009f,.0034f,.0009f),Quat::rotZ(a+.25f),seam);
    }

    for (int i = 0; i < (vintage?2:utility?4:3); ++i) {
        const float a = i == 0 ? -.10f : i == 1 ? PI+.10f : utility?-HALF_PI+(i==2?.47f:-.47f):-HALF_PI;
        const Quat rot = Quat::rotZ(a);
        addBox(out, Vec3(std::cos(a), std::sin(a), 0.0f) * (radius * 0.5f),
               Vec3(radius * 0.5f, vintage?.010f:.013f, 0.010f), rot, vintage?kChrome:dark);
        if(vintage) for(int n=0;n<3;++n) {
            Vec3 p(std::cos(a)*(.068f+n*.024f),std::sin(a)*(.068f+n*.024f),.0105f);
            addCyl(out,p,p+Vec3(0,0,.001f),.006f,Vec3(.03f),12);
        }
    }
    // A turned centre boss meets the spokes with a radiused leather pad.
    const float boss=vintage?.036f:race?.047f:utility?.061f:.057f;
    addCyl(out,{0,0,-.012f},{0,0,.022f},boss,dark,48);
    sweepArc({0,0,.021f},{0,0,1},{1,0,0},{0,1,0},boss-.007f,0,TWO_PI,48,.008f,.008f,dark,out);
    addCyl(out,{0,0,.019f},{0,0,.029f},boss-.007f,hubCol,48);
    if(race) for(int i=0;i<6;++i) {
        float a=TWO_PI*i/6;
        Vec3 p(.032f*std::cos(a),.032f*std::sin(a),.029f);
        addCyl(out,p,p+Vec3(0,0,.002f),.0028f,kChrome,6);
    }
    for (float side : {-1.f,1.f}) {
        const Quat rot = Quat::rotZ(-.10f*side);
        if(!vintage) {
            // Thumb rests and the recessed switch pads rotate with the rim.
            Vec3 shoulder=Vec3(side*.130f,-.014f,.002f);
            addSphere(out,shoulder,.026f,dark,16,10);
            addBox(out,Vec3(side*.093f,-.010f,.004f),Vec3(.039f,.017f,.007f),rot,dark);
            if(race) {
                Vec3 centre(side*.098f,.013f,-.038f);
                addBox(out,centre,{.011f,.060f,.004f},rot,hubCol);
                addBox(out,centre+Vec3(-side*.016f,.004f,.019f),{.022f,.012f,.019f},rot,dark);
                Vec3 mark=centre+Vec3(0,.047f,.005f);
                addBox(out,mark,{.006f,.001f,.0008f},rot,kChrome);
                if(side<0) addBox(out,mark,{.001f,.006f,.0008f},rot,kChrome);
            }
        }
        addBox(out, Vec3(side*.103f,-.021f,.012f),Vec3(.050f,.004f,.004f),rot,kChrome);
        if (!vintage) for (int i=0;i<3;++i) addBox(out, Vec3(side*(.074f+.018f*i),-.009f,.013f),
                                     Vec3(.007f,.006f,.003f),rot,hubCol);
    }
    addCyl(out,{0,0,.027f},{0,0,.032f},.021f,dark,32);
    sweepArc(Vec3(0,0,.032f),Vec3(0,0,1),Vec3(1,0,0),Vec3(0,1,0),.021f,0,TWO_PI,32,.002f,.002f,kChrome,out);
    if(race||kind==CarKind::Muscle)
        sweepArc(Vec3(),Vec3(0,0,1),Vec3(1,0,0),Vec3(0,1,0),radius,HALF_PI-.041f,HALF_PI+.041f,
                 5,.0177f,.0177f,kind==CarKind::Rally?Vec3(.99f,.68f,.05f):Vec3(.89f,.08f,.029f),out);
    if(!vintage && !race) {
        // Broad leather airbag pad on the road and utility wheels.
        const Vec3 cover=kind==CarKind::Regent?style.hide:hubCol;
        cityCar::pad(out,{0,0,.014f},{utility?.073f:.065f,.052f,.024f},.022f,cover,Quat::identity());
        addCyl(out,{0,0,.037f},{0,0,.040f},.023f,dark,36);
        sweepArc({0,0,.040f},{0,0,1},{1,0,0},{0,1,0},.022f,0,TWO_PI,36,.0015f,.0015f,kChrome,out);
        addBox(out,{0,0,.041f},{.013f,.0015f,.001f},Quat::identity(),kChrome);
    }
    if(race) {
        if(style.rim==Rim::Square) {
            cityCar::pad(out,{0,0,.020f},{.076f,.039f,.018f},.016f,dark,Quat::identity());
            addBox(out,{0,.004f,.040f},{.043f,.003f,.002f},Quat::identity(),style.light);
        }
        for(float side:{-1.f,1.f}) {
            Vec3 p(side*.099f,.022f,.020f);
            addBox(out,{side*.096f,.013f,0},{.027f,.041f,.009f},Quat::rotZ(-side*.13f),dark);
            addCyl(out,p-Vec3(0,0,.012f),p+Vec3(0,0,.009f),.011f,side>0?style.light:Vec3(.68f,.055f,.022f),16);
            for(int n=0;n<4;++n)
                addBox(out,{side*(.081f+n*.011f),.047f,.010f},{.003f,.002f,.002f},Quat::identity(),style.light);
        }
        for(auto& v:out.verts) {
            float limit=radius*(style.rim==Rim::Square?.67f:style.rim==Rim::D?.78f:.85f);
            if(v.pos.y < -limit) v.pos.y=-limit+.22f*(v.pos.y+limit);
            if(style.rim==Rim::Square && v.pos.y>limit) v.pos.y=limit+.30f*(v.pos.y-limit);
        }
    }
    cityCar::finishCabin(out,kind,true);
    finishMesh(out, 0);
}

void CarBody::buildChrome(const ChassisSpec& s, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();

    const float L = s.bodyLength, W = s.bodyWidth, H = s.bodyHeight;
    const float g = -s.cgHeight;
    const float hz = L * 0.5f;
    const Vec3 black(0.06f, 0.06f, 0.07f);

    // Front bumper bar, proud of the panel so the chrome reads from the side.
    addBox(out, Vec3(0.0f, g + 0.26f * H,  0.508f * L),
           Vec3(0.48f * W, 0.042f * H, 0.028f * L), Quat::identity(), kChrome);
    addBox(out, Vec3(0.0f, g + 0.26f * H, -0.508f * L),
           Vec3(0.46f * W, 0.040f * H, 0.026f * L), Quat::identity(), kChrome);

    // Bumper guards - the two bullets on a 50s face.
    for (int side = 0; side < 2; ++side) {
        const float sx = side ? 1.0f : -1.0f;
        addCyl(out,
              Vec3(sx * 0.18f * W, g + 0.18f * H, 0.528f * L),
              Vec3(sx * 0.18f * W, g + 0.36f * H, 0.528f * L),
              0.020f, kChrome, 8);
        addSphere(out, Vec3(sx * 0.18f * W, g + 0.37f * H, 0.528f * L),
                  0.022f, kChrome, 8, 6);
    }

    // Grille sits BETWEEN the headlights, not over them.
    addBox(out, Vec3(0.0f, g + 0.44f * H, 0.504f * L),
           Vec3(0.20f * W, 0.080f * H, 0.014f * L), Quat::identity(), black);
    for (int i = -4; i <= 4; ++i) {
        addBox(out, Vec3((float)i * 0.038f * W, g + 0.44f * H, 0.518f * L),
               Vec3(0.006f * W, 0.070f * H, 0.010f * L), Quat::identity(), kChrome);
    }
    addBox(out, Vec3(0.0f, g + 0.52f * H, 0.516f * L),
           Vec3(0.21f * W, 0.010f * H, 0.012f * L), Quat::identity(), kChrome);
    addBox(out, Vec3(0.0f, g + 0.36f * H, 0.516f * L),
           Vec3(0.21f * W, 0.010f * H, 0.012f * L), Quat::identity(), kChrome);

    // Hood bullets and a small ornament.
    for (int i = -2; i <= 2; ++i) {
        addSphere(out, Vec3((float)i * 0.055f * W, g + 0.66f * H, 0.36f * L),
                  0.011f, kChrome, 8, 6);
    }
    addBox(out, Vec3(0.0f, g + 0.70f * H, 0.40f * L),
           Vec3(0.010f, 0.022f, 0.028f), Quat::identity(), kChrome);

    // Side spears along the two-tone break.
    const float spearY = g + 0.50f * H;
    for (int side = 0; side < 2; ++side) {
        const float sx = side ? 1.0f : -1.0f;
        addBox(out, Vec3(sx * 0.47f * W, spearY, 0.04f * L),
               Vec3(0.008f, 0.011f, 0.34f * L), Quat::identity(), kChrome);
    }

    // Headlight bezels.
    for (int side = 0; side < 2; ++side) {
        const float sx = side ? 1.0f : -1.0f;
        const Vec3 hp(sx * 0.34f * W, g + 0.46f * H, 0.505f * L);
        sweepArc(hp, Vec3(0, 0, 1), Vec3(1, 0, 0), Vec3(0, 1, 0),
                 0.108f, 0.0f, TWO_PI, 16, 0.016f, 0.014f, kChrome, out);
        const Vec3 tp(sx * 0.35f * W, g + 0.47f * H, -0.455f * L);
        sweepArc(tp, Vec3(0, 0, 1), Vec3(1, 0, 0), Vec3(0, 1, 0),
                 0.052f, 0.0f, TWO_PI, 12, 0.010f, 0.008f, kChrome, out);
    }

    (void)hz;
    finishMesh(out, 0);
}

Vec3 carPaint(CarKind k) {
    if(const auto* v=fleetVariant(k)) return v->paint;
    switch (k) {
    case CarKind::Hatchback: return Vec3(.33f, .54f, .63f);
    case CarKind::HotHatch:  return Vec3(.75f, .036f, .042f);
    case CarKind::Sports:    return Vec3(.235f, .557f, .967f);
    case CarKind::Muscle:    return Vec3(.77f, .16f, .037f);
    case CarKind::Rally:     return Vec3(.04f, .17f, .69f);
    case CarKind::Van:       return Vec3(.82f, .80f, .72f);
    case CarKind::EV:        return Vec3(.24f, .64f, .57f);
    case CarKind::Sedan:     return Vec3(.543f, .577f, .632f);
    case CarKind::Wagon:     return Vec3(.035f, .21f, .175f);
    case CarKind::SUV:       return Vec3(.53f, .395f, .225f);
    case CarKind::BoxTruck:  return Vec3(.038f, .346f, .535f);
    case CarKind::CityBus:   return Vec3(.952f, .456f, .051f);
    default:                 return Vec3(0.5f, 0.5f, 0.5f);
    }
}

// The cabins name things as the drawings do: a local `belt` or `front` beside the
// member of that name is meant.
#pragma warning(push)
#pragma warning(disable : 4456 4457 4458 4459)
#include "CarDesign.inl"
#pragma warning(pop)

// ============================= DeformMesh ===================================
bool DeformMesh::create(Renderer& gfx, const SimpleMeshData& d, const Vec3& pivot) {
    release();
    m_base = d;
    // refresh() derives normals from the winding, so the winding has to be
    // the engine's before the first dent, whoever built the mesh.
    orientToNormals(m_base);
    m_work = d.verts;
    m_pivot = pivot;
    m_version = 0xFFFFFFFFu;
    m_frozen = false;
    if (d.verts.empty() || d.idx.empty()) return false;

    // The buffer is written by the CPU whenever the car is hit, so it is a
    // dynamic mesh rather than the renderer's usual immutable one.
    gfx.updateDynamicMesh(m_mesh, d.verts, m_base.idx);
    if (!m_mesh.vb) { release(); return false; }
    return true;
}

void DeformMesh::release() {
    m_mesh.release();
    m_base.verts.clear();
    m_base.idx.clear();
    m_work.clear();
    m_version = 0xFFFFFFFFu;
}

void DeformMesh::refresh(Renderer& gfx, const DentField& field) {
    if (!m_mesh.vb || m_frozen || m_version == field.version()) return;
    m_version = field.version();
    if (!field.count()) {
        // Factory normals include the rolled edges at panel boundaries.
        gfx.updateDynamicMesh(m_mesh,m_base.verts,m_base.idx);
        return;
    }

    const size_t n = m_base.verts.size();
    for (size_t i = 0; i < n; ++i) {
        const Vec3 at = m_base.verts[i].pos;
        m_work[i] = m_base.verts[i];
        m_work[i].pos = at + field.displace(at);
        m_work[i].nrm = Vec3(0, 0, 0);

        // Paint does not fold. Past a couple of centimetres of travel the
        // colour is scraped off the crease and what is left is bare steel and
        // primer - which is what makes a dent read as damage from any angle,
        // where a smooth deformation of a perfectly painted panel can look like
        // nothing more than a reflection.
        const float bare = saturate((field.depthAt(at) - 0.018f) / 0.075f);
        if (bare > 0.0f) {
            const Vec3 steel(0.42f, 0.42f, 0.44f);
            const float grain = 0.85f + 0.3f * (crumpleNoise(at * 21.0f) * 0.5f + 0.5f);
            m_work[i].col = lerp(m_base.verts[i].col, steel * grain, bare * 0.85f);
        }
    }

    // Normals from the deformed triangles. The winding is the engine's one
    // rule, made sure of in create(): the geometric cross product points OUT
    // of the solid, so it is the outward normal as it stands.
    for (size_t t = 0; t + 2 < m_base.idx.size(); t += 3) {
        const uint32_t a = m_base.idx[t], b = m_base.idx[t + 1], c = m_base.idx[t + 2];
        const Vec3 g = cross(m_work[b].pos - m_work[a].pos, m_work[c].pos - m_work[a].pos);
        if (lengthSq(g) < 1.0e-14f) continue;
        const Vec3 nn = normalize(g);
        m_work[a].nrm += nn;
        m_work[b].nrm += nn;
        m_work[c].nrm += nn;
    }
    for (size_t i = 0; i < n; ++i) {
        m_work[i].nrm = normalizeSafe(m_work[i].nrm, m_base.verts[i].nrm);
        Vec3 tg = cross(Vec3(0, 1, 0), m_work[i].nrm);
        if (lengthSq(tg) < 1.0e-6f) tg = Vec3(1, 0, 0);
        tg = normalize(tg);
        m_work[i].tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
        m_work[i].tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
        m_work[i].tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
    }

    gfx.updateDynamicMesh(m_mesh, m_work, m_base.idx);
}

} // namespace pm
