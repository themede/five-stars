// NyGrime.cpp - where dirt lies. See NyGrime.h.
#include "NyGrime.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

constexpr float kPave = .015f, kRoad = .027f;            // over the pavement (.012) and the road (.020)
constexpr float kFoot = .85f, kInner = .60f;             // reach from a wall, from a kerb
constexpr float kFaint = .15f;                          // less than this nobody sees, so it is not laid
constexpr float kFelt = .055f;                          // over the mats NyRoofsPlant rolls out on a roof (.045)

float chance(float x, float z, float k) {
    const float s = std::sin(x * 12.9898f + z * 78.233f + k * 37.719f) * 43758.547f;
    return s - std::floor(s);
}
float chance(const Vec3& p, float k) { return chance(p.x + p.y * 3.17f, p.z, k); }

// Some houses are looked after, some never were.
float kept(const Vec3& p) {
    const float h = chance(p, 91);
    return h < .30f ? .16f : h < .70f ? .60f : 1.0f;
}
// Runs along an edge without a step from one piece to the next.
float along(float s, float k) {
    const float a = std::floor(s), t = s - a, u = t * t * (3 - 2 * t);
    return lerpf(chance(a, k, 5), chance(a + 1, k, 5), u);
}

} // namespace

void NyGrime::floor(Grime k, const NyRect& r, float y, const float (&lies)[4], float seed) {
    const uint32_t at = (uint32_t)m_out.verts.size();
    const float X[4] = { r.x0, r.x1, r.x1, r.x0 }, Z[4] = { r.z1, r.z1, r.z0, r.z0 };
    SimpleVertex v;
    v.nrm = Vec3(0, 1, 0);
    v.col = Vec3((float)(int)k + .5f * (seed - std::floor(seed)), r.x1 - r.x0, r.z1 - r.z0);
    for (int i = 0; i < 4; ++i) {
        v.pos = Vec3(X[i], y, Z[i]);
        v.uv[0] = X[i] - r.x0; v.uv[1] = Z[i] - r.z0;
        v.tan[0] = (int8_t)std::lround(127.0f * clampf(lies[i], 0.0f, 1.0f));
        m_out.verts.push_back(v);
    }
    m_out.idx.insert(m_out.idx.end(), { at, at + 1, at + 2, at, at + 2, at + 3 });
}

void NyGrime::wall(Grime k, const Vec3& top, const Vec3& right, const Vec3& out, float wide, float high, float left, float right_, float seed) {
    const uint32_t at = (uint32_t)m_out.verts.size();
    SimpleVertex v;
    v.nrm = out;
    v.col = Vec3((float)(int)k + .5f * (seed - std::floor(seed)), wide, high);
    for (int i = 0; i < 4; ++i) {
        const float x = i == 1 || i == 2 ? wide : 0.0f, y = i < 2 ? high : 0.0f;        // down from the top
        v.pos = top + right * x - Vec3(0, y, 0) + out * .004f;
        v.uv[0] = x; v.uv[1] = y;
        v.tan[0] = (int8_t)std::lround(127.0f * clampf(x > 0 ? right_ : left, 0.0f, 1.0f));
        m_out.verts.push_back(v);
    }
    m_out.idx.insert(m_out.idx.end(), { at, at + 1, at + 2, at, at + 2, at + 3 });
}

void NyGrime::block(const NyBlock& b, const NyEdges& edges, const std::vector<NyRect>& holes, const SimpleMeshData& panes) {
    auto open = [&](float x, float z) {
        for (const NyRect& h : holes) if (x > h.x0 && x < h.x1 && z > h.z0 && z < h.z1) return false;
        return true;
    };
    // A strip along an edge from a to b, `reach` wide towards `in`, thick at the edge. In
    // short lengths, each with its own amount at both ends, so it comes and goes.
    auto strip = [&](const Vec3& a, const Vec3& dir, const Vec3& in, float len, float reach, float y, float most, float k) {
        const int n = std::max(1, (int)std::lround(len / 4.0f));
        const float step = len / (float)n;
        for (int i = 0; i < n; ++i) {
            const Vec3 p = a + dir * (step * (float)i), q = p + dir * step + in * reach, mid = (p + q) * .5f;
            if (!open(mid.x, mid.z)) continue;
            const NyRect r{ std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z) };
            auto lies = [&](float x, float z) {
                const Vec3 o = Vec3(x, 0, z) - a;
                if (dot(o, in) > .5f * reach) return 0.0f;
                const float s = dot(Vec3(x, 0, z), dir);
                return most * clampf(1.25f * along(s * .19f, k) * (.55f + .9f * along(s * .43f, k + 7)), 0.0f, 1.0f);
            };
            const float at[4] = { lies(r.x0, r.z1), lies(r.x1, r.z1), lies(r.x1, r.z0), lies(r.x0, r.z0) };
            if (at[0] + at[1] + at[2] + at[3] > .30f) floor(Grime::Skirt, r, y, at, chance(mid, k));
        }
    };
    int side = 0;
    for (const NyEdges::Run& r : edges.runs()) {
        const float k = 11.0f + 2.0f * (float)side++;
        strip(r.from + r.in * NyEdges::kBack, r.along, r.in, r.len, kInner, kPave, .70f, k);
        strip(r.from - r.in * .012f, r.along, -r.in, r.len, .75f, kRoad, .95f, k + 1);
        // On the pavement itself: gum where people stand about, now and then a spill.
        for (float s = 1.5f; s < r.len - 2.0f; s += 3.4f) {
            const Vec3 key = r.from + r.along * s;
            const float t = chance(key, 21);
            const Vec3 p = key + r.in * lerpf(1.3f, 3.6f, chance(key, 22)) + r.along * chance(key, 23);
            if (t > .72f || !open(p.x, p.z)) continue;
            const bool spill = t < .15f;
            const float h = spill ? lerpf(.28f, .75f, chance(key, 24)) : .85f, a = lerpf(.35f, 1.0f, chance(key, 25));
            floor(spill ? Grime::Stain : Grime::Gum, { p.x - h, p.z - h, p.x + h, p.z + h }, kPave + .001f, { a, a, a, a }, chance(key, 26));
        }
    }
    // Water stands on a flat roof before it finds the drain.
    for (const NyBox& x : b.boxes) {
        if (!x.drawn || !x.roof || std::min(x.half.x, x.half.z) < 2.6f) continue;
        const int n = std::min(6, 1 + (int)(x.half.x * x.half.z / 26.0f));
        for (int i = 0; i < n; ++i) {
            const Vec3 key = x.center + Vec3((float)i * 1.7f, 0, (float)i * .9f);
            const float h = std::min(lerpf(.8f, 2.6f, chance(key, 31)), .45f * std::min(x.half.x, x.half.z)), a = lerpf(.45f, 1.0f, chance(key, 32));
            const float px = x.center.x + (2 * chance(key, 33) - 1) * (x.half.x - h - .3f), pz = x.center.z + (2 * chance(key, 34) - 1) * (x.half.z - h - .3f);
            floor(Grime::Pond, { px - h, pz - h, px + h, pz + h }, x.center.y + x.half.y + kFelt, { a, a, a, a }, chance(key, 35));
        }
    }
    // Under the sills. The front of a house has one keeper: near panes share an amount.
    for (size_t i = 0; i + 3 < panes.verts.size(); i += 4) {
        const SimpleVertex* v = &panes.verts[i];
        const float mark = v[0].col.z * 16.0f;
        if (std::fabs(v[0].nrm.y) > .1f || mark < 1.8f || mark > 3.4f) continue;
        Vec3 lo = v[0].pos, hi = v[0].pos;
        for (int c = 1; c < 4; ++c) { lo = minV(lo, v[c].pos); hi = maxV(hi, v[c].pos); }
        const Vec3 n = v[0].nrm, right = cross(Vec3(0, 1, 0), n), mid = (lo + hi) * .5f;
        const float wide = std::fabs(dot(hi - lo, right));
        const float often = kept(Vec3(std::floor(mid.x / 9.0f), n.x + 2 * n.z, std::floor(mid.z / 9.0f)));
        if (lo.y < 1.0f || wide < .5f || chance(mid, 41) > (.04f + .46f * often) * (mark > 2.7f ? .35f : 1.0f)) continue;      // an office has it washed
        const float over = .12f, high = std::min(lerpf(.45f, 1.5f, chance(mid, 42)), lo.y - .3f), a = often * lerpf(.45f, 1.0f, chance(mid, 43));
        if (a < kFaint) continue;
        wall(Grime::Streak, Vec3(mid.x, lo.y - .08f, mid.z) - right * (.5f * wide + over), right, n, wide + 2 * over, high, a, a * lerpf(.4f, 1.0f, chance(mid, 44)), chance(mid, 45));
    }
}

// The floor along the foot of a wall. Thick at the wall, nothing at arm's length; where the
// wall ends in the open it runs out, where the next house goes on it goes on.
void NyGrime::foot(const Vec3& left, const Vec3& right, const Vec3& n, float wide, float up, const std::function<bool(const Vec3&)>& hidden) {
    if (std::max(std::fabs(n.x), std::fabs(n.z)) < .999f) return;                 // pieces lie square to the city
    const int c = std::max(1, (int)std::lround(wide / 4.0f));
    const float step = wide / (float)c, reach = up > .6f ? kFoot : .45f, k = n.x + 2 * n.z;
    auto lies = [&](float s) {
        const bool first = s < .01f, last = s > wide - .01f;
        if ((first || last) && !hidden(left + right * (last ? wide + .2f : -.2f) - n * .2f + Vec3(0, up, 0))) return 0.0f;
        const float w = dot(left + right * s, right);
        return clampf(1.25f * along(w * .19f, k) * (.55f + .9f * along(w * .43f, k + 7)), 0.0f, 1.0f);
    };
    for (int i = 0; i < c; ++i) {
        const Vec3 p = left + right * (step * (float)i), q = p + right * step + n * reach, mid = (p + q) * .5f;
        const float a = lies(step * (float)i), b = lies(step * (float)(i + 1));
        if (a + b < .30f || hidden(Vec3(mid.x, up, mid.z))) continue;
        const NyRect r{ std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z) };
        auto corner = [&](float x, float z) {
            const Vec3 o = Vec3(x, 0, z) - p;
            return dot(o, n) > .5f * reach ? 0.0f : dot(o, right) > .5f * step ? b : a;
        };
        floor(Grime::Skirt, r, kPave, { corner(r.x0, r.z1), corner(r.x1, r.z1), corner(r.x1, r.z0), corner(r.x0, r.z0) }, chance(mid, k));
    }
}

void NyGrime::walls(const SimpleMeshData& m, const std::function<bool(const Vec3&)>& hidden) {
    const size_t count = m.idx.size();
    for (size_t i = 0; i + 5 < count; i += 6) {
        // A quad: two triangles that share the edge 0-2.
        if (m.idx[i] != m.idx[i + 3] || m.idx[i + 2] != m.idx[i + 4]) continue;
        const SimpleVertex* v[4] = { &m.verts[m.idx[i]], &m.verts[m.idx[i + 1]], &m.verts[m.idx[i + 2]], &m.verts[m.idx[i + 5]] };
        const Vec3 n = v[0]->nrm;
        if (std::fabs(n.y) > .05f || dot(n, v[2]->nrm) < .99f) continue;
        Vec3 lo = v[0]->pos, hi = v[0]->pos;
        for (int c = 1; c < 4; ++c) { lo = minV(lo, v[c]->pos); hi = maxV(hi, v[c]->pos); }
        const Vec3 right = cross(Vec3(0, 1, 0), n), mid = (lo + hi) * .5f;
        const float wide = dot(v[0]->pos - mid, right) != 0 ? 2 * std::fabs(dot(v[0]->pos - mid, right)) : 0, high = hi.y - lo.y;
        if (wide < .5f || high < .12f) continue;
        // A gable or a slope is no rectangle: its corners would hang in the air.
        bool square = true;
        for (const SimpleVertex* c : v) square = square && (c->pos.y - lo.y < .02f || hi.y - c->pos.y < .02f);
        if (!square) continue;
        const Vec3 left = Vec3(mid.x, 0, mid.z) - right * (.5f * wide);
        if (lo.y > -.3f && lo.y < .03f && hi.y > .1f) foot(left, right, n, wide, std::min(hi.y * .5f, 1.0f), hidden);
        const bool stands = high > 1.3f && lo.y > -.2f && lo.y < .25f, ends = high > 3.0f && hi.y > 4.0f;
        if (wide < .9f || (!stands && !ends)) continue;
        if (hidden(Vec3(mid.x, lo.y + 1.0f, mid.z) + n * .35f)) continue;
        const float often = kept(mid), s0 = dot(mid, right) - .5f * wide;
        if (stands) {
            const int c = std::max(1, (int)std::lround(wide / 2.8f));
            const float step = wide / (float)c, up = lerpf(.40f, .85f, chance(mid, 51));
            for (int k = 0; k < c; ++k) {
                auto lies = [&](float s) { return (.30f + .70f * often) * clampf(.25f + 1.1f * along((s0 + s) * .27f, 61), 0.0f, 1.0f); };
                const float s = step * (float)k;
                wall(Grime::Foot, left + right * s + Vec3(0, lo.y + up, 0), right, n, step, up, lies(s), lies(s + step), chance(mid, 52.0f + (float)k));
            }
        }
        if (ends) {
            const int c = std::max(1, (int)(wide / 4.5f));
            const float step = wide / (float)c;
            for (int k = 0; k < c; ++k) {
                const Vec3 key = mid + right * (step * (float)k);
                if (chance(key, 71) > .15f + .60f * often) continue;
                const float w = step * lerpf(.45f, 1.0f, chance(key, 72)), off = (step - w) * chance(key, 73), a = often * lerpf(.4f, .9f, chance(key, 74));
                if (a < kFaint) continue;
                wall(Grime::Streak, left + right * (step * (float)k + off) + Vec3(0, hi.y, 0), right, n, w, std::min(lerpf(.9f, 3.2f, chance(key, 75)), high), a, a, chance(key, 76));
            }
        }
    }
}

void NyGrime::roads(const RoadNet& net, const std::function<SimpleMeshData&(const Vec3&)>& at) {
    for (int l = 0; l < net.linkCount(); ++l) {
        const RoadLink& L = net.link(l);
        if (L.fast()) continue;
        for (int d = 0; d < 2; ++d)
            for (int j = 0; j < L.lanes[d]; ++j) {
                const LaneRef q{ l, d, j };
                const float len = net.laneLength(q);
                for (float s = 2.0f; s < len - 1.0f; ) {
                    const Vec3 p = net.lanePoint(q, s), right = cross(Vec3(0, 1, 0), net.laneDirAt(q, s));
                    // Cars wait in front of the lights, so there it is thick.
                    const bool waits = s > len - 16.0f;
                    const float t = chance(p, 81);
                    if (t < (waits ? .85f : .42f)) {
                        const float h = lerpf(.22f, waits ? .75f : .55f, chance(p, 82)), a = lerpf(.35f, 1.0f, chance(p, 83));
                        const Vec3 c = p + right * (.7f * (chance(p, 84) - .5f));
                        NyGrime(at(c)).floor(Grime::Oil, { c.x - h, c.z - h, c.x + h, c.z + h }, c.y + kRoad, { a, a, a, a }, chance(p, 85));
                    }
                    s += (waits ? 1.6f : 5.0f) + 4.0f * chance(p, 86) * (waits ? .4f : 1.0f);
                }
            }
    }
}

} // namespace pm
