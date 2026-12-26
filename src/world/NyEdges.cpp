// NyEdges.cpp - kerbs. See NyEdges.h.
#include "NyEdges.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// The road is drawn at .020 and a pavement at .012, both flat for whoever walks on
// them, so a kerb can only be a low one: its dark face does the rest.
constexpr float kPave = .012f, kHigh = .060f, kLow = .026f;
constexpr float kStone = .15f;                           // width of the stone
constexpr float kRamp0 = 3.3f, kRamp1 = 4.4f;            // from a corner: lowered so far, whole from there

float chance(const Vec3& p, float k) {
    const float s = std::sin(p.x * 12.9898f + p.z * 78.233f + k * 37.719f) * 43758.547f;
    return s - std::floor(s);
}

// Four corners with a colour each and a surface coordinate of their own.
void sheet(SimpleMeshData& m, const Vec3 (&p)[4], const Vec3 (&col)[4], const float (&uv)[4][2]) {
    const uint32_t at = (uint32_t)m.verts.size();
    const Vec3 t = normalizeSafe(p[1] - p[0], Vec3(1, 0, 0));
    Vec3 n = normalizeSafe(cross(t, p[3] - p[0]), Vec3(0, 1, 0));
    const bool under = n.y < 0.0f;
    if (under) n = -n;
    SimpleVertex v;
    v.nrm = n;
    v.tan[0] = (int8_t)std::lround(t.x * 127); v.tan[1] = (int8_t)std::lround(t.y * 127);
    v.tan[2] = (int8_t)std::lround(t.z * 127); v.tan[3] = under ? -127 : 127;
    for (int i = 0; i < 4; ++i) {
        v.pos = p[i]; v.col = col[i];
        v.uv[0] = uv[i][0]; v.uv[1] = uv[i][1];
        m.verts.push_back(v);
    }
    if (under) m.idx.insert(m.idx.end(), { at, at + 2, at + 1, at, at + 3, at + 2 });
    else       m.idx.insert(m.idx.end(), { at, at + 1, at + 2, at, at + 2, at + 3 });
}

} // namespace

NyEdges::NyEdges(const NyBlock& b, const RoadNet& net) {
    // A lawn or a square has no wall on its building line.
    m_walls = b.zone != NyZone::Park && b.zone != NyZone::Landmark && b.zone != NyZone::Shore && b.zone != NyZone::Quay;
    if (b.zone == NyZone::Shore) return;
    const Vec3 E(1, 0, 0), N(0, 0, 1);
    const Run side[4] = { { Vec3(b.px0, 0, b.pz0), E, N, b.px1 - b.px0, { false, false } }, { Vec3(b.px0, 0, b.pz1), E, -N, b.px1 - b.px0, { false, false } },
                          { Vec3(b.px0, 0, b.pz0), N, E, b.pz1 - b.pz0, { false, false } }, { Vec3(b.px1, 0, b.pz0), N, -E, b.pz1 - b.pz0, { false, false } } };
    auto road = [&](const Run& s, float d) {
        const Vec3 p = s.from + s.along * d - s.in * .7f;
        const int i = net.nearestLink(p, .5f);
        return i >= 0 && !net.link(i).fast();
    };
    for (int i = 0; i < 4; ++i) {
        const Run& s = side[i];
        if (s.len < 6.0f) continue;
        const int n = std::max(2, (int)(s.len / 3.0f));
        const float step = s.len / (float)n;
        float open = -1.0f;
        for (int k = 0; k <= n; ++k) {
            const bool on = k < n && road(s, ((float)k + .5f) * step);
            if (on && open < 0.0f) open = (float)k * step;
            if (!on && open >= 0.0f) {
                const float end = (float)k * step;
                if (end - open > 5.0f) {
                    Run r = s;
                    r.from = s.from + s.along * open;
                    r.len = end - open;
                    r.corner[0] = open < .1f;
                    r.corner[1] = end > s.len - .1f;
                    m_runs.push_back(r);
                }
                open = -1.0f;
            }
        }
    }
}

void NyEdges::lay(const std::vector<NyRect>& holes, NyPart& out) const {
    SimpleMeshData &stone = out.of(NySkin::Stone), &pave = out.of(NySkin::Pavement);
    for (const Run& r : m_runs) {
        auto top = [&](float d) {
            float h = kHigh;
            for (int e = 0; e < 2; ++e) {
                const float off = e ? r.len - d : d;
                if (r.corner[e]) h = std::min(h, kLow + (kHigh - kLow) * clampf((off - kRamp0) / (kRamp1 - kRamp0), 0.0f, 1.0f));
            }
            return h;
        };
        std::vector<float> cut{ 0.0f };
        const float ends[4] = { kRamp0, kRamp1, r.len - kRamp1, r.len - kRamp0 };
        if (r.len > 2.5f * kRamp1) {
            cut.push_back(ends[0]); cut.push_back(ends[1]);
            const int n = std::max(1, (int)std::lround((ends[2] - ends[1]) / 6.0f));      // a new stone's tone every six metres
            for (int i = 1; i < n; ++i) cut.push_back(ends[1] + (ends[2] - ends[1]) * (float)i / (float)n);
            cut.push_back(ends[2]); cut.push_back(ends[3]);
        }
        cut.push_back(r.len);
        for (size_t i = 0; i + 1 < cut.size(); ++i) {
            const float d0 = cut[i], d1 = cut[i + 1], h0 = top(d0), h1 = top(d1);
            const Vec3 a = r.from + r.along * d0, b = r.from + r.along * d1, mid = (a + b) * .5f + r.in * .2f;
            bool gone = false;
            for (const NyRect& h : holes) gone = gone || (mid.x > h.x0 && mid.x < h.x1 && mid.z > h.z0 && mid.z < h.z1);
            if (gone) continue;
            const float tone = .84f + .30f * chance(mid, 1), cold = chance(mid, 2);
            const Vec3 grey = Vec3(.375f, .375f, .385f + .02f * cold) * tone, face = grey * .58f, slab(.29f, .29f, .282f);
            // Stones twice as long as the blocks of the tile, inside one of its courses.
            const float row = .15f + .30f * std::floor(8.0f * chance(mid, 3)), u0 = .5f * d0, u1 = .5f * d1;
            auto at = [&](const Vec3& p, float in, float y) { return p + r.in * in + Vec3(0, y, 0); };
            sheet(stone, { at(a, -.022f, .016f), at(b, -.022f, .016f), at(b, .012f, h1), at(a, .012f, h0) }, { face, face, grey * .9f, grey * .9f },
                  { { u0, row - .06f }, { u1, row - .06f }, { u1, row - .02f }, { u0, row - .02f } });
            sheet(stone, { at(a, .012f, h0), at(b, .012f, h1), at(b, kStone, h1), at(a, kStone, h0) }, { grey, grey, grey, grey },
                  { { u0, row - .02f }, { u1, row - .02f }, { u1, row + .11f }, { u0, row + .11f } });
            sheet(pave, { at(a, kStone, h0), at(b, kStone, h1), at(b, kBack, kPave), at(a, kBack, kPave) }, { slab, slab, slab, slab },
                  { { a.x + a.z, .40f }, { b.x + b.z, .40f }, { b.x + b.z, .52f }, { a.x + a.z, .52f } });
        }
    }
}

} // namespace pm
