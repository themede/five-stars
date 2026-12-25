#include "Highway.h"
#include "Ground.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kCell = 16.0f;
constexpr float kSame = 0.9f;        // two surfaces this close are one road
constexpr float kRailThick = 0.20f;
const Vec3 kUp(0, 1, 0);

inline float dotXZ(const Vec3& a, const Vec3& b) { return a.x * b.x + a.z * b.z; }
// The way along the road at a cross section, from its right vector.
inline Vec3 along(const Vec3& right) { return Vec3(-right.z, 0, right.x); }
}

float GroundProbe::height(float x, float z) const {
    if (onFloor) return floor;
    float y = ground ? ground->heightAt(x, z) : 0.0f;
    if (tops && tops->noGround(x, z, refY)) y = kDeep;
    float up;
    return raised(x, z, up) ? std::max(y, up) : y;
}

float GroundProbe::fallen(void* user, float x, float z) {
    const GroundProbe& g = *static_cast<const GroundProbe*>(user);
    const float y = g.height(x, z);
    if (y > g.refY - 0.8f || !g.tops) return y;
    return g.tops->wallBetween(g.refX, g.refZ, x, z, g.refY + 0.6f) ? g.refY : y;
}

bool GroundProbe::raised(float x, float z, float& y) const {
    DeckHit h;
    h.y = 0.0f;
    const bool deck = decks && decks->below(x, z, refY + reach, h);
    float top = 0.0f;
    const bool box = tops && tops->below(x, z, refY + StandTops::kStep, top);
    if (deck) y = h.y;
    if (box && (!deck || top > y)) y = top;
    return deck || box;
}

void Decks::clear() {
    m_strips.clear(); m_rails.clear(); m_solids.clear(); m_discs.clear(); m_bents.clear();
    m_quads.clear(); m_railCells.clear();
    m_w = m_h = 0;
}

int Decks::cell(float x, float z) const {
    const int cx = (int)std::floor((x - m_x0) / kCell), cz = (int)std::floor((z - m_z0) / kCell);
    if (cx < 0 || cz < 0 || cx >= m_w || cz >= m_h) return -1;
    return cz * m_w + cx;
}

// The quad is what lies between two cross sections, so neighbours share an edge
// exactly: there is no crack between them and no overlap.
bool Decks::onQuad(const Quad& q, float x, float z, float& t, float& side) const {
    const Strip& s = m_strips[(size_t)q.strip];
    const size_t i = (size_t)q.i;
    const Vec3 P(x, 0, z);
    const float a = dotXZ(P - s.p[i], along(s.right[i]));
    const float b = dotXZ(s.p[i + 1] - P, along(s.right[i + 1]));
    if (a < 0.0f || b < 0.0f || a + b < 1e-5f) return false;
    t = a / (a + b);
    const Vec3 c = lerp(s.p[i], s.p[i + 1], t);
    side = dotXZ(P - c, lerp(s.right[i], s.right[i + 1], t));
    return side <= lerpf(s.r[i], s.r[i + 1], t) && -side <= lerpf(s.l[i], s.l[i + 1], t);
}

bool Decks::below(float x, float z, float maxY, DeckHit& hit) const {
    bool found = false;
    hit.y = -1e9f;
    const int c = cell(x, z);
    if (c >= 0)
        for (const Quad& q : m_quads[(size_t)c]) {
            float t, side;
            if (!onQuad(q, x, z, t, side)) continue;
            const Strip& s = m_strips[(size_t)q.strip];
            const Vec3 &p0 = s.p[(size_t)q.i], &p1 = s.p[(size_t)q.i + 1];
            const float y = lerpf(p0.y, p1.y, t);
            if (y > maxY || y <= hit.y) continue;
            hit.y = y;
            hit.grade = (p1.y - p0.y) / std::max(lengthXZ(p1 - p0), 0.01f);
            hit.link = s.link;
            found = true;
        }
    for (const Disc& d : m_discs)
        if (d.c.y <= maxY && d.c.y > hit.y && sq(x - d.c.x) + sq(z - d.c.z) < sq(d.r)) {
            hit.y = d.c.y; hit.grade = 0; hit.link = -1;
            found = true;
        }
    return found;
}

float Decks::ceiling(float x, float z, float y) const {
    float best = 1e9f;
    const int c = cell(x, z);
    if (c < 0) return best;
    for (const Quad& q : m_quads[(size_t)c]) {
        float t, side;
        if (!onQuad(q, x, z, t, side)) continue;
        const Strip& s = m_strips[(size_t)q.strip];
        const float under = lerpf(s.p[(size_t)q.i].y, s.p[(size_t)q.i + 1].y, t) - kThick;
        if (under > y) best = std::min(best, under);
    }
    return best;
}

void Decks::index() {
    float x1 = -1e9f, z1 = -1e9f;
    m_x0 = m_z0 = 1e9f;
    for (const Strip& s : m_strips)
        for (size_t i = 0; i < s.p.size(); ++i) {
            const float w = std::max(s.l[i], s.r[i]) + 1.0f;
            m_x0 = std::min(m_x0, s.p[i].x - w); x1 = std::max(x1, s.p[i].x + w);
            m_z0 = std::min(m_z0, s.p[i].z - w); z1 = std::max(z1, s.p[i].z + w);
        }
    m_w = (int)((x1 - m_x0) / kCell) + 1;
    m_h = (int)((z1 - m_z0) / kCell) + 1;
    m_quads.assign((size_t)m_w * m_h, {});
    for (int si = 0; si < (int)m_strips.size(); ++si) {
        const Strip& s = m_strips[(size_t)si];
        for (int i = 0; i + 1 < (int)s.p.size(); ++i) {
            Vec3 lo(1e9f, 0, 1e9f), hi(-1e9f, 0, -1e9f);
            for (int k = i; k <= i + 1; ++k)
                for (float w : { -s.l[(size_t)k], s.r[(size_t)k] }) {
                    const Vec3 q = s.p[(size_t)k] + s.right[(size_t)k] * w;
                    lo = minV(lo, q); hi = maxV(hi, q);
                }
            for (int z = (int)((lo.z - m_z0) / kCell); z <= (int)((hi.z - m_z0) / kCell); ++z)
                for (int x = (int)((lo.x - m_x0) / kCell); x <= (int)((hi.x - m_x0) / kCell); ++x)
                    if (x >= 0 && z >= 0 && x < m_w && z < m_h)
                        m_quads[(size_t)z * m_w + x].push_back({ si, i });
        }
    }
}

void Decks::build(const RoadNet& net) {
    m_strips.clear(); m_rails.clear(); m_solids.clear(); m_bents.clear();
    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (!L.fast() || L.shape < 0) continue;
        const RoadShape& S = net.shape(L.shape);
        Strip s;
        s.link = li;
        s.p = S.p;
        s.right = S.right;
        s.median = L.median > 0.0f;
        const float w = L.halfWidth() + kShoulder;
        s.l.assign(s.p.size(), w);
        s.r = s.l;
        if (L.cls == RoadClass::Ramp) {
            // A little wider than its lane, but the lane's own width where it
            // meets the highway, so the two edges run into one another.
            auto meets = [&](int n) {
                const RoadNode& N = net.node(n);
                for (int k = 0; k < N.legs; ++k)
                    if (net.link(N.leg[k]).cls == RoadClass::Highway) return true;
                return false;
            };
            const bool ma = meets(L.a), mb = meets(L.b);
            for (size_t i = 0; i < s.p.size(); ++i) {
                const float at = S.step * (float)i;
                float d = 1e9f;
                if (ma) d = std::min(d, at);
                if (mb) d = std::min(d, S.length - at);
                const float extra = 0.6f * smoothstep01((d - 6.0f) / 25.0f);
                s.l[i] += extra; s.r[i] += extra;
            }
        }
        m_strips.push_back(std::move(s));
    }
    if (m_strips.empty()) return;
    index();
    widenGores(net);
    index();
    layRails(net);
    layColumns(net);
    laySolids();
}

// Where a ramp leaves a highway the two decks part slowly, and for a few metres
// the slot between them is narrower than a car. Close it.
void Decks::widenGores(const RoadNet& net) {
    for (Strip& r : m_strips) {
        if (net.link(r.link).cls != RoadClass::Ramp) continue;
        for (const Strip& h : m_strips) {
            if (net.link(h.link).cls != RoadClass::Highway) continue;
            for (size_t i = 0; i < r.p.size(); ++i)
                for (size_t j = 0; j + 1 < h.p.size(); ++j) {
                    if (std::fabs(h.p[j].x - r.p[i].x) + std::fabs(h.p[j].z - r.p[i].z) > 40.0f) continue;
                    const float a = dotXZ(r.p[i] - h.p[j], along(h.right[j]));
                    const float b = dotXZ(h.p[j + 1] - r.p[i], along(h.right[j + 1]));
                    if (a < 0 || b < 0) continue;
                    const Vec3 c = lerp(h.p[j], h.p[j + 1], a / std::max(a + b, 1e-4f));
                    if (std::fabs(c.y - r.p[i].y) > 0.5f) continue;
                    const float u = dotXZ(r.p[i] - c, h.right[j]);
                    const bool left = dotXZ(c - r.p[i], r.right[i]) < 0.0f;
                    float& mine = left ? r.l[i] : r.r[i];
                    const float gap = std::fabs(u) - (u > 0 ? h.r[j] : h.l[j]) - mine;
                    if (gap > 0.0f && gap < 2.6f) mine += gap + 0.3f;
                }
        }
    }
}

bool Decks::covered(int strip, const Vec3& p) const {
    for (const Disc& d : m_discs)
        if (std::fabs(d.c.y - p.y) < kSame && sq(p.x - d.c.x) + sq(p.z - d.c.z) < sq(d.r)) return true;
    const int c = cell(p.x, p.z);
    if (c < 0) return false;
    for (const Quad& q : m_quads[(size_t)c]) {
        if (q.strip == strip) continue;
        float t, side;
        if (!onQuad(q, p.x, p.z, t, side)) continue;
        const Strip& s = m_strips[(size_t)q.strip];
        if (std::fabs(lerpf(s.p[(size_t)q.i].y, s.p[(size_t)q.i + 1].y, t) - p.y) < kSame) return true;
    }
    return false;
}

void Decks::layRails(const RoadNet& net) {
    for (int si = 0; si < (int)m_strips.size(); ++si) {
        Strip& s = m_strips[(size_t)si];
        const RoadLink& L = net.link(s.link);
        const size_t n = s.p.size();
        s.railL.assign(n, 0);
        s.railR.assign(n, 0);
        const float step = net.shape(L.shape).step, len = net.shape(L.shape).length;
        for (size_t i = 0; i + 1 < n; ++i) {
            const Vec3 mid = (s.p[i] + s.p[i + 1]) * 0.5f;
            const Vec3 mr = normalizeSafe(s.right[i] + s.right[i + 1], s.right[i]);
            if (mid.y > 0.35f) {
                const Vec3 outL = mid - mr * (0.5f * (s.l[i] + s.l[i + 1]) + 0.4f);
                const Vec3 outR = mid + mr * (0.5f * (s.r[i] + s.r[i + 1]) + 0.4f);
                if (!covered(si, outL)) {
                    s.railL[i] = 1;
                    m_rails.push_back({ s.p[i] - s.right[i] * s.l[i], s.p[i + 1] - s.right[i + 1] * s.l[i + 1],
                                        s.right[i], s.right[i + 1], false });
                }
                if (!covered(si, outR)) {
                    s.railR[i] = 1;
                    m_rails.push_back({ s.p[i] + s.right[i] * s.r[i], s.p[i + 1] + s.right[i + 1] * s.r[i + 1],
                                        -s.right[i], -s.right[i + 1], false });
                }
            }
            if (s.median) {
                // Not across the mouth of the junction the highway ends at.
                const float a = step * (float)i, b = a + step;
                const bool ok = (net.node(L.a).freeFlow || a > 16.0f) &&
                                (net.node(L.b).freeFlow || b < len - 16.0f);
                if (ok) m_rails.push_back({ s.p[i], s.p[i + 1], s.right[i], s.right[i + 1], true });
            }
        }
    }
    m_railCells.assign((size_t)m_w * m_h, {});
    for (int i = 0; i < (int)m_rails.size(); ++i) {
        const Vec3 lo = minV(m_rails[(size_t)i].a, m_rails[(size_t)i].b);
        const Vec3 hi = maxV(m_rails[(size_t)i].a, m_rails[(size_t)i].b);
        for (int z = (int)((lo.z - m_z0) / kCell); z <= (int)((hi.z - m_z0) / kCell); ++z)
            for (int x = (int)((lo.x - m_x0) / kCell); x <= (int)((hi.x - m_x0) / kCell); ++x)
                if (x >= 0 && z >= 0 && x < m_w && z < m_h) m_railCells[(size_t)z * m_w + x].push_back(i);
    }
}

void Decks::layColumns(const RoadNet& net) {
    auto busy = [&](const Vec3& p, float deckY) {
        for (int li = 0; li < net.linkCount(); ++li) {
            const RoadLink& L = net.link(li);
            if (L.fast()) continue;
            const Vec3 d = p - net.node(L.a).pos;
            const float s = dotXZ(d, L.dir), side = dotXZ(d, L.right);
            if (s > -9.0f && s < L.length + 9.0f && std::fabs(side) < L.halfWidth() + 1.4f) return true;
        }
        DeckHit h;                              // another road between here and the ground
        for (float dx : { -1.4f, 0.0f, 1.4f })
            for (float dz : { -1.4f, 0.0f, 1.4f })
                if (below(p.x + dx, p.z + dz, deckY - 2.0f, h) && h.link >= 0) return true;
        return false;
    };
    for (const Strip& s : m_strips) {
        const RoadLink& L = net.link(s.link);
        const bool ramp = L.cls == RoadClass::Ramp;
        const float step = net.shape(L.shape).step;
        const int every = std::max(1, (int)std::lround(24.0f / step));
        for (int i = every / 2; i < (int)s.p.size(); i += every) {
            for (int k : { 0, 1, -1, 2, -2 }) {
                const int j = i + k;
                if (j < 1 || j + 1 >= (int)s.p.size()) continue;
                const Vec3 p = s.p[(size_t)j], r = s.right[(size_t)j];
                if (p.y < 3.6f) break;
                bool spanned = false;
                for (const auto& sp : spans) spanned = spanned || (!ramp && p.x > sp.first && p.x < sp.second);
                if (spanned) break;
                // On a rock: none under a road that lies on it, short ones under one over it.
                bool onDisc = false;
                float foot = p.x > waterX - 1.0f && p.x < landX ? -14.0f : 0.0f;
                for (const Disc& d : m_discs)
                    if (sq(p.x - d.c.x) + sq(p.z - d.c.z) < sq(d.r + 2.0f)) { onDisc = p.y < d.c.y + 3.0f; foot = d.c.y; }
                if (onDisc) break;
                const float half = (ramp && L.laneCount() < 2) ? 0.0f : L.halfWidth() - 2.2f;
                if (busy(p - r * half, p.y) || busy(p + r * half, p.y)) continue;
                m_bents.push_back({ p - Vec3(0, kThick, 0), r, half, foot });
                break;
            }
        }
    }
}

void Decks::laySolids() {
    for (const Bent& b : m_bents) {
        for (int k = (b.half > 0 ? -1 : 0); k <= 1; k += 2) {
            const Vec3 c = b.top + b.right * (b.half * (float)k);
            const float w = b.half > 0 ? 0.50f : 0.62f;
            m_solids.push_back({ Vec3(c.x, 0.5f * (b.top.y + b.foot), c.z),
                                 Vec3(w, 0.5f * (b.top.y - b.foot), w), Kind::Pier });
            if (b.half <= 0) break;
        }
        if (b.half > 0)
            m_solids.push_back({ b.top - Vec3(0, 0.55f, 0),
                                 Vec3(std::fabs(b.right.x) * (b.half + 1.2f) + 0.45f * std::fabs(b.right.z), 0.55f,
                                      std::fabs(b.right.z) * (b.half + 1.2f) + 0.45f * std::fabs(b.right.x)), Kind::Cap });
    }
    for (const Strip& s : m_strips)
        for (size_t i = 0; i + 1 < s.p.size(); ++i) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            for (size_t k = i; k <= i + 1; ++k)
                for (float w : { -s.l[k], s.r[k] }) {
                    const Vec3 q = s.p[k] + s.right[k] * w;
                    lo = minV(lo, q); hi = maxV(hi, q);
                }
            // Just under the road, never in it: the road itself is below().
            const float top = lo.y - 0.06f;
            if (top < 0.45f) continue;
            const bool wall = top < 3.6f;
            const float bottom = wall ? 0.0f : lo.y - kThick;
            m_solids.push_back({ Vec3(0.5f * (lo.x + hi.x), 0.5f * (top + bottom), 0.5f * (lo.z + hi.z)),
                                 Vec3(0.5f * (hi.x - lo.x), 0.5f * (top - bottom), 0.5f * (hi.z - lo.z)),
                                 wall ? Kind::Wall : Kind::Slab });
        }
    for (const Rail& r : m_rails) {
        const Vec3 lo = minV(r.a, r.b), hi = maxV(r.a, r.b);
        m_solids.push_back({ Vec3(0.5f * (lo.x + hi.x), 0.5f * (lo.y - 0.3f + hi.y + kRailHigh), 0.5f * (lo.z + hi.z)),
                             Vec3(0.5f * (hi.x - lo.x) + 0.12f, 0.5f * (hi.y + kRailHigh - lo.y + 0.3f),
                                  0.5f * (hi.z - lo.z) + 0.12f), Kind::Rail });
    }
}

bool Decks::hold(const Vec3& centre, float yaw, float halfWidth, float halfLength,
                 float bottomY, Contact& out) const {
    if (m_rails.empty()) return false;
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw)), r(f.z, 0, -f.x);
    Vec3 c = centre;
    out.push = Vec3();
    bool any = false;
    const float reach = halfLength + halfWidth;
    for (int pass = 0; pass < 3; ++pass) {
        float worst = 1e-4f;
        Vec3 wn, wp;
        const int x0 = std::max(0, (int)std::floor((c.x - reach - m_x0) / kCell));
        const int x1 = std::min(m_w - 1, (int)std::floor((c.x + reach - m_x0) / kCell));
        const int z0 = std::max(0, (int)std::floor((c.z - reach - m_z0) / kCell));
        const int z1 = std::min(m_h - 1, (int)std::floor((c.z + reach - m_z0) / kCell));
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x)
                for (int ri : m_railCells[(size_t)z * m_w + x]) {
                    const Rail& R = m_rails[(size_t)ri];
                    const float y = 0.5f * (R.a.y + R.b.y);
                    if (bottomY < y - 0.8f || bottomY > y + kRailHigh) continue;
                    Vec3 ta(-R.na.z, 0, R.na.x), tb(-R.nb.z, 0, R.nb.x);
                    if (dotXZ(ta, R.b - R.a) < 0) { ta = -ta; tb = -tb; }
                    for (int k = 0; k < 8; ++k) {
                        static const float ex[8] = { -1, 1, -1, 1, -1, 1, 0, 0 };
                        static const float ez[8] = { 1, 1, -1, -1, 0, 0, 1, -1 };
                        const Vec3 P = c + r * (halfWidth * ex[k]) + f * (halfLength * ez[k]);
                        const float a = dotXZ(P - R.a, ta), b = dotXZ(R.b - P, tb);
                        if (a < 0 || b < 0) continue;
                        const float t = a / std::max(a + b, 1e-4f);
                        const Vec3 E = lerp(R.a, R.b, t);
                        Vec3 N = normalizeSafe(lerp(R.na, R.nb, t), R.na);
                        const float dc = dotXZ(c - E, N);
                        if (R.both) { if (dc < 0) N = -N; }
                        else if (dc < -0.25f) continue;      // outside it, on another road
                        const float depth = kRailThick - dotXZ(P - E, N);
                        if (depth > worst) { worst = depth; wn = N; wp = Vec3(E.x, bottomY + 0.45f, E.z); }
                    }
                }
        if (worst <= 1e-3f || worst > 3.0f) break;
        if (!any) { out.normal = wn; out.point = wp; }
        any = true;
        c += wn * worst;
        out.push += wn * worst;
    }
    return any;
}

} // namespace pm
