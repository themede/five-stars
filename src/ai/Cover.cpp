#include "Cover.h"
#include <cmath>

namespace pm {
namespace {

bool pointInAabb(const Vec3& p, const Vec3& mn, const Vec3& mx) {
    return p.x >= mn.x && p.x <= mx.x &&
           p.y >= mn.y && p.y <= mx.y &&
           p.z >= mn.z && p.z <= mx.z;
}

bool segmentHitsAabb(const Vec3& a, const Vec3& b, const Vec3& mn, const Vec3& mx) {
    const Vec3 d = b - a;
    float tmin = 0.0f, tmax = 1.0f;
    const float ao[3] = { a.x, a.y, a.z };
    const float dd[3] = { d.x, d.y, d.z };
    const float lo[3] = { mn.x, mn.y, mn.z };
    const float hi[3] = { mx.x, mx.y, mx.z };
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(dd[i]) < 1e-8f) {
            if (ao[i] < lo[i] || ao[i] > hi[i]) return false;
            continue;
        }
        const float inv = 1.0f / dd[i];
        float t1 = (lo[i] - ao[i]) * inv;
        float t2 = (hi[i] - ao[i]) * inv;
        if (t1 > t2) { const float tmp = t1; t1 = t2; t2 = tmp; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    return true;
}

bool boxCanCover(const CoverBox& b) {
    const float top = b.center.y + b.half.y;
    const float bot = b.center.y - b.half.y;
    if (b.half.y < 0.28f) return false;     // kerb
    if (top < 0.40f)      return false;
    if (bot > 1.40f)      return false;     // hanging sign, a roof you walk under
    return true;
}

void stanceHeights(float stance, float& chest, float& head) {
    const float t = saturate(stance);
    chest = lerpf(0.20f, 1.25f, t);
    head  = lerpf(0.26f, 1.62f, t);
}

float rayQuality(const Vec3& eye, const Vec3& chest, const Vec3& head,
                 const CoverBox* boxes, int count,
                 int* hitBox, float* hitTop) {
    int cBox = -1, hBox = -1;
    float cTop = 0.0f, hTop = 0.0f;
    const float chestOpen = coverOpen(eye, chest, boxes, count, &cBox, &cTop);
    const float headOpen  = coverOpen(eye, head,  boxes, count, &hBox, &hTop);
    if (hitBox) *hitBox = (hBox >= 0) ? hBox : cBox;
    if (hitTop) *hitTop = (hTop > 0.0f) ? hTop : cTop;
    if (headOpen < 0.05f)  return 1.0f;
    if (chestOpen < 0.05f) return 0.42f;
    return 0.0f;
}

} // namespace

float coverOpen(const Vec3& a, const Vec3& b,
                const CoverBox* boxes, int count,
                int* hitBox, float* hitTop) {
    if (hitBox) *hitBox = -1;
    if (hitTop) *hitTop = 0.0f;
    if (!boxes || count <= 0) return 1.0f;
    if (lengthSq(b - a) < 1.0e-6f) return 1.0f;

    float open = 1.0f;
    int   best = -1;
    float bestTop = 0.0f;
    for (int i = 0; i < count && open > 1.0e-4f; ++i) {
        const CoverBox& w = boxes[i];
        if (!boxCanCover(w)) continue;
        const Vec3 mn = w.center - w.half;
        const Vec3 mx = w.center + w.half;
        const bool aIn = pointInAabb(a, mn, mx);
        const bool bIn = pointInAabb(b, mn, mx);
        if (aIn && bIn) continue;
        if (!segmentHitsAabb(a, b, mn, mx)) continue;
        open = 0.0f;
        best = i;
        bestTop = mx.y;
    }
    if (hitBox) *hitBox = best;
    if (hitTop) *hitTop = bestTop;
    return open;
}

CoverProbe coverProbe(const Vec3& pos, float stance,
                      const CoverThreat* threats, int nThreat,
                      const CoverBox* boxes, int nBox) {
    CoverProbe out;
    if (boxes && nBox > 0) {
        for (int i = 0; i < nBox; ++i) {
            const CoverBox& w = boxes[i];
            if (!boxCanCover(w)) continue;
            const Vec3 mn = w.center - w.half;
            const Vec3 mx = w.center + w.half;
            // A body inside the solid is not standing in cover, it is in the wall.
            const Vec3 sample(pos.x, pos.y + 0.90f, pos.z);
            if (pointInAabb(sample, mn, mx)) {
                out.inside = true;
                out.quality = 0.0f;
                out.grade = CoverGrade::Exposed;
                out.box = i;
                return out;
            }
        }
    }
    if (!threats || nThreat <= 0) {
        out.quality = 0.0f;
        out.grade = CoverGrade::Exposed;
        return out;
    }

    float chestH = 0.0f, headH = 0.0f;
    stanceHeights(stance, chestH, headH);
    const Vec3 chest = pos + Vec3(0.0f, chestH, 0.0f);
    const Vec3 head  = pos + Vec3(0.0f, headH,  0.0f);

    float worst = 2.0f;
    int   bestBox = -1;
    float bestTop = 0.0f;
    for (int t = 0; t < nThreat; ++t) {
        const CoverThreat& th = threats[t];
        const Vec3 eye = th.pos + Vec3(0.0f, th.eye, 0.0f);
        const Vec3 side = normalize(Vec3(-(th.pos.z - pos.z), 0.0f, th.pos.x - pos.x));
        const float rad = std::max(0.0f, th.radius);
        const int rays = (rad > 0.05f) ? 3 : 1;
        float seen = 2.0f;
        int   hit = -1;
        float top = 0.0f;
        for (int r = 0; r < rays; ++r) {
            const float k = (rays == 1) ? 0.0f : (float)(r - 1) * rad;
            const Vec3 e = eye + side * k;
            int box = -1;
            float ht = 0.0f;
            const float q = rayQuality(e, chest, head, boxes, nBox, &box, &ht);
            if (q < seen) { seen = q; hit = box; top = ht; }
        }
        if (seen < worst) {
            worst = seen;
            bestBox = hit;
            bestTop = top;
        }
    }

    out.quality = saturate(worst);
    out.box     = bestBox;
    out.height  = bestTop;
    if (out.quality >= 0.85f)      out.grade = CoverGrade::Full;
    else if (out.quality >= 0.30f) out.grade = CoverGrade::Partial;
    else                           out.grade = CoverGrade::Exposed;
    return out;
}

void CoverField::setBoxes(const CoverBox* boxes, int count) {
    m_nBox = 0;
    if (!boxes || count <= 0) return;
    const int n = count < kMaxBoxes ? count : kMaxBoxes;
    for (int i = 0; i < n; ++i) m_boxes[i] = boxes[i];
    m_nBox = n;
}

void CoverField::clearThreats() { m_nThreat = 0; }

void CoverField::addThreat(const CoverThreat& t) {
    if (m_nThreat >= kMaxThreats) return;
    m_threats[m_nThreat++] = t;
}

void CoverField::setThreat(const Vec3& pos, float eye) {
    clearThreats();
    CoverThreat t;
    t.pos = pos;
    t.eye = eye;
    addThreat(t);
}

CoverProbe CoverField::probe(const Vec3& pos, float stance) const {
    return coverProbe(pos, stance, m_threats, m_nThreat, m_boxes, m_nBox);
}

bool CoverField::slotBlocked(const Vec3& p, float radius) const {
    const float pad = radius;
    const Vec3 sample(p.x, p.y + 0.90f, p.z);
    for (int i = 0; i < m_nBox; ++i) {
        const CoverBox& w = m_boxes[i];
        if (!boxCanCover(w)) continue;
        const Vec3 mn = w.center - w.half - Vec3(pad, 0.0f, pad);
        const Vec3 mx = w.center + w.half + Vec3(pad, 0.0f, pad);
        if (pointInAabb(sample, mn, mx)) return true;
    }
    return false;
}

int CoverField::buildSlots(float clearance) {
    m_nSlot = 0;
    const float c = std::max(0.20f, clearance);
    for (int i = 0; i < m_nBox && m_nSlot < kMaxSlots; ++i) {
        const CoverBox& b = m_boxes[i];
        if (!boxCanCover(b)) continue;
        const float top = b.center.y + b.half.y;
        const bool low = top < 1.35f;
        const float y = 0.0f;

        struct Cand { float ox, oz, nx, nz, peek; };
        const Cand cand[8] = {
            {  0.0f,  b.half.z + c,  0.0f,  1.0f, 0.0f },
            {  0.0f, -b.half.z - c,  0.0f, -1.0f, 0.0f },
            {  b.half.x + c,  0.0f,  1.0f,  0.0f, 0.0f },
            { -b.half.x - c,  0.0f, -1.0f,  0.0f, 0.0f },
            {  b.half.x + c,  b.half.z + c,  0.7071f,  0.7071f, 1.0f },
            {  b.half.x + c, -b.half.z - c,  0.7071f, -0.7071f, 1.0f },
            { -b.half.x - c,  b.half.z + c, -0.7071f,  0.7071f, 1.0f },
            { -b.half.x - c, -b.half.z - c, -0.7071f, -0.7071f, 1.0f },
        };
        for (int k = 0; k < 8 && m_nSlot < kMaxSlots; ++k) {
            CoverSlot s;
            s.pos    = Vec3(b.center.x + cand[k].ox, y, b.center.z + cand[k].oz);
            s.normal = Vec3(cand[k].nx, 0.0f, cand[k].nz);
            s.box    = i;
            s.peek   = cand[k].peek;
            s.low    = low;
            s.reserved = -1;
            s.quality  = 0.0f;
            if (slotBlocked(s.pos, 0.18f)) continue;
            m_slots[m_nSlot++] = s;
        }
    }
    scoreSlots(1.0f);
    return m_nSlot;
}

void CoverField::scoreSlots(float stance) {
    for (int i = 0; i < m_nSlot; ++i) {
        CoverSlot& s = m_slots[i];
        const float st = s.low ? std::min(stance, 0.50f) : stance;
        s.quality = probe(s.pos, st).quality;
    }
}

float CoverField::slotScore(const CoverSlot& s, const Vec3& from, float stance) const {
    const float st = s.low ? std::min(stance, 0.50f) : stance;
    const CoverProbe p = probe(s.pos, st);
    if (p.inside) return -1.0f;
    if (p.quality < 0.28f) return -1.0f;

    const float dist = lengthXZ(s.pos - from);
    float threatNear = 0.0f;
    for (int i = 0; i < m_nThreat; ++i) {
        const float d = lengthXZ(s.pos - m_threats[i].pos);
        // Hiding three metres from the muzzle is a fistfight, not cover.
        if (d < 5.00f) threatNear += (5.00f - d);
    }
    // Prefer real hide, then a short run, then a corner you can peek from.
    return p.quality * 2.20f
         + s.peek * 0.08f
         - dist * 0.035f
         - threatNear * 0.45f;
}

int CoverField::pick(const Vec3& from, int occupant, float maxDist, float stance) {
    if (m_nSlot <= 0) buildSlots();
    int   best = -1;
    float bestS = -1.0e9f;
    const float lim = std::max(1.0f, maxDist);
    for (int i = 0; i < m_nSlot; ++i) {
        CoverSlot& s = m_slots[i];
        if (s.reserved >= 0 && s.reserved != occupant) continue;
        if (lengthXZ(s.pos - from) > lim) continue;
        const float sc = slotScore(s, from, stance);
        if (sc < 0.0f) continue;
        if (sc > bestS) { bestS = sc; best = i; }
    }
    if (best < 0) return -1;
    // Drop a previous claim from this occupant so they do not hold two corners.
    if (occupant >= 0) {
        for (int i = 0; i < m_nSlot; ++i)
            if (m_slots[i].reserved == occupant && i != best)
                m_slots[i].reserved = -1;
        m_slots[best].reserved = occupant;
    }
    return best;
}

void CoverField::release(int occupant) {
    if (occupant < 0) return;
    for (int i = 0; i < m_nSlot; ++i)
        if (m_slots[i].reserved == occupant)
            m_slots[i].reserved = -1;
}

} // namespace pm
