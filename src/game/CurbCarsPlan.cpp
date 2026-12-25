// CurbCarsPlan.cpp - see the header.
#include "CurbCarsPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float outside(const Vec3& lo, const Vec3& hi, const Vec3& p) {
    return std::hypot(std::max({ lo.x - p.x, p.x - hi.x, 0.0f }), std::max({ lo.z - p.z, p.z - hi.z, 0.0f }));
}
} // namespace

void CurbCarsPlan::make(const CurbCars& curb, const Vec3& eye) {
    m_items.clear();
    for (int ci : curb.awake()) {
        const CurbCars::Cell& cell = curb.cells()[(size_t)ci];
        const float cellAway = outside(cell.lo, cell.hi, eye);
        if (cellAway > kSight) continue;
        if (cellAway > kFarRow) { m_items.push_back({ CurbShow::Square, ci, 2, cellAway, cell.lo, cell.hi }); continue; }
        for (int gi : cell.groups) {
            const CurbCars::Group& g = curb.groups()[(size_t)gi];
            const float away = outside(g.lo, g.hi, eye);
            if (away > kTouch) {
                const bool close = away < kRow;
                m_items.push_back({ close ? CurbShow::Row : CurbShow::FarRow, gi, close ? 1 : 2, away, g.lo, g.hi });
                continue;
            }
            for (int i = g.first; i < g.first + g.count; ++i) {
                if (curb.isLoose(i)) continue;
                const CurbCar c = curb.carAt(i);
                if (!c.here) continue;
                const Vec3 p = curb.places()[(size_t)i].at, r(3, 0, 3);
                const float off = lengthXZ(p - eye) - 2;
                m_items.push_back({ CurbShow::Single, i, off < kTouch ? 0 : 1, std::max(off, 0.0f), p - r, p + r + Vec3(0, 3, 0) });
            }
        }
    }
    const std::vector<CurbPose>& loose = curb.loose();
    for (size_t i = 0; i < loose.size(); ++i) {
        const Vec3 r(4.2f, 0, 4.2f);
        const float off = std::max(lengthXZ(loose[i].pos - eye) - 2, 0.0f);
        if (off > kSight || (loose[i].merged && off > 32)) continue;                   // a ticket is not seen from further off
        m_items.push_back({ CurbShow::Loose, (int)i, off < kTouch + 4 ? 0 : off < kFarRow ? 1 : 2, off, loose[i].pos - r, loose[i].pos + r + Vec3(0, 3.5f, 0) });
    }
}

// In step with CurbCarStock::draw and CurbCarsRender::draw.
int CurbCarsPlan::draws(const CurbCars& curb, const CurbItem& i, CurbPass pass) {
    const bool scene = pass == CurbPass::Scene;
    if (pass == CurbPass::Shadow) {
        if (i.away > kShadow || i.show == CurbShow::Square || i.show == CurbShow::FarRow) return 0;
        return i.show == CurbShow::Loose && curb.loose()[(size_t)i.index].merged ? 0 : 2;
    }
    switch (i.show) {
    case CurbShow::Single: return scene && i.lod == 0 ? 4 : 3;
    case CurbShow::Row: return 3;
    case CurbShow::Loose: {
        const CurbPose& p = curb.loose()[(size_t)i.index];
        const int extra = (p.clamp >= 0) + (p.ticket && scene);
        if (p.merged) return extra;
        if (i.lod == 2) return 2;
        int n = 3 + extra + (p.moving && i.away < 45 ? 4 : 0);
        if (scene && i.lod == 0) n += p.broken ? kNyCarPanes + 1 : 1;
        if (scene) for (int k = 0; k < kNyCarLamps; ++k) n += p.lit >> k & 1;
        return n;
    }
    default: return 1;
    }
}

void CurbCarsPlan::planes(const Mat4& m, float out[6][4]) {
    // Row vectors: clip = p * M, so they come out of the columns.
    for (int r = 0; r < 4; ++r) {
        const float x = m.m[r][0], y = m.m[r][1], z = m.m[r][2], w = m.m[r][3];
        out[0][r] = w + x; out[1][r] = w - x; out[2][r] = w + y; out[3][r] = w - y; out[4][r] = z; out[5][r] = w - z;
    }
}
bool CurbCarsPlan::sees(const float planes[6][4], const Vec3& lo, const Vec3& hi) {
    for (int i = 0; i < 6; ++i) {
        const float* q = planes[i];
        if (q[0] * (q[0] > 0 ? hi.x : lo.x) + q[1] * (q[1] > 0 ? hi.y : lo.y) + q[2] * (q[2] > 0 ? hi.z : lo.z) + q[3] < 0) return false;
    }
    return true;
}

} // namespace pm
