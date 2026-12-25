// The mover and the few shapes its files share.
#include "NyScenesThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;

Mat4 sceneSpan(const Vec3& a, const Vec3& b, float thick) {
    const Vec3 d = b - a;
    const float l = std::max(length(d), 1e-3f);
    const Vec3 f = length(d) > 1e-3f ? d * (1.0f / l) : Vec3(0, 0, 1);
    const Vec3 r = normalizeSafe(cross(std::fabs(f.y) > .95f ? Vec3(0, 0, 1) : kUp, f), Vec3(1, 0, 0)), u = cross(f, r);
    Mat4 m;
    const Vec3 row[4] = { r * thick, u * thick, f * l, a };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i].x; m.m[i][1] = row[i].y; m.m[i][2] = row[i].z; }
    return m;
}

NyScenesThings::NyScenesThings() {
    models.resize((size_t)kSceneThings);
    nyscene::buildFood(models);
    nyscene::buildTrade(models);
    nyscene::buildWorks(models);
    nyscene::buildHome(models);
    nyscene::buildPlay(models);
}

namespace nyscene {
void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, d - a) + cross(d - c, b - c), kUp);
    facing(m, n, a, b, c, d, col);
    facing(m, -n, a, b, c, d, col * .8f);
}

void parasol(NyPart& p, const Vec3& foot, float y, float r, const Vec3& a, const Vec3& b) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    rod(m, foot, Vec3(foot.x, y + .42f, foot.z), .022f, .018f, kWhite * .8f, 6);
    const Vec3 top(foot.x, y + .40f, foot.z);
    const int n = 8;
    for (int i = 0; i < n; ++i) {
        const float u = TWO_PI * ((float)i - .5f) / n, v = TWO_PI * ((float)i + .5f) / n;
        const Vec3 q(foot.x + r * std::sin(u), y, foot.z + r * std::cos(u)), w(foot.x + r * std::sin(v), y, foot.z + r * std::cos(v)), out((q.x + w.x) * .5f - foot.x, .9f * r, (q.z + w.z) * .5f - foot.z);
        const Vec3 qm = lerp(top, q, .55f) + Vec3(0, .07f, 0), wm = lerp(top, w, .55f) + Vec3(0, .07f, 0), col = i % 2 ? a : b;
        tri(m, out, top, qm, wm, col); tri(m, -out, top, qm, wm, col * .6f);
        cloth(m, qm, wm, w, q, col);
        const Vec3 d(0, -.13f, 0);
        cloth(m, q, w, w + d, q + d, col * .92f);
    }
}

void wheel(SimpleMeshData& m, const Vec3& c, float r, float thick, const Vec3& tyre, const Vec3& rim, int spokes) {
    const int n = 14;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / n, b = TWO_PI * (float)(i + 1) / n;
        const Vec3 p = c + Vec3(0, std::cos(a), std::sin(a)) * r, q = c + Vec3(0, std::cos(b), std::sin(b)) * r, s = lerp(c, p, .86f), t = lerp(c, q, .86f), h(thick * .5f, 0, 0);
        facing(m, p + q - c * 2.0f, p - h, q - h, q + h, p + h, tyre);
        facing(m, c * 2.0f - p - q, s - h, t - h, t + h, s + h, rim);
        for (float e : { -1.0f, 1.0f }) facing(m, Vec3(e, 0, 0), p + h * e, q + h * e, t + h * e, s + h * e, tyre * 1.2f);
    }
    for (int i = 0; i < spokes; ++i) { const float a = PI * (float)i / (float)spokes; const Vec3 d = Vec3(0, std::cos(a), std::sin(a)) * (r * .86f); beam(m, c - d, c + d, .005f + .02f * thick, rim); }
    rod(m, c - Vec3(thick * .8f, 0, 0), c + Vec3(thick * .8f, 0, 0), .028f, .028f, rim, 6);
}

void stripes(SimpleMeshData& m, float x0, float x1, float z0, float y0, float z1, float y1, int n, const Vec3& a, const Vec3& b, float drop) {
    for (int i = 0; i < n; ++i) {
        const float u = lerpf(x0, x1, (float)i / (float)n), v = lerpf(x0, x1, (float)(i + 1) / (float)n);
        const Vec3 col = i % 2 ? a : b, l(u, y1, z1), r(v, y1, z1), d(0, -drop, .02f);
        cloth(m, Vec3(u, y0, z0), Vec3(v, y0, z0), r, l, col);
        if (drop <= 0.0f) continue;
        cloth(m, l, r, r + d, l + d, col * .95f);
        for (float s : { -1.0f, 1.0f }) tri(m, Vec3(0, 0, s), l + d, r + d, (l + r) * .5f + d * 1.6f, col * .95f);
    }
}

void words(SimpleMeshData& m, const Vec3& foot, float high, const char* s, const Vec3& col, float wide, const Vec3& out) {
    const float w = textWidth(s, high);
    nykit::text(m, foot, out, w > wide ? high * wide / w : high, s, col);
}
}
} // namespace pm
