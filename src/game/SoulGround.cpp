#include "SoulGround.h"
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>

namespace pm {
using folk::unit;

SoulGround SoulGround::of(const MindsPlaces& places, const MindsNet& net) {
    SoulGround g;
    g.m_all.reserve(places.all().size());
    for (const MindSpot& s : places.all()) {
        SoulSpot o;
        o.kind = s.kind; o.at = Vec3(s.at.x, 0, s.at.z); o.shop = s.shop; o.from = s.from; o.to = s.to; o.name = s.name;
        o.piece = s.on.good() ? net.piece(s.on.strip) : -1;
        // A dead bit of pavement is nowhere anybody could walk from.
        if (o.piece >= 0 && net.pieceLong(o.piece) < 1000.0f) o.piece = -1;
        g.m_all.push_back(o);
    }
    g.index();
    return g;
}

void SoulGround::index() {
    for (auto& k : m_of) k.clear();
    if (m_all.empty()) return;
    float x1 = -1e9f, z1 = -1e9f;
    m_x0 = m_z0 = 1e9f;
    for (const SoulSpot& s : m_all) {
        m_x0 = std::min(m_x0, s.at.x); m_z0 = std::min(m_z0, s.at.z);
        x1 = std::max(x1, s.at.x); z1 = std::max(z1, s.at.z);
    }
    m_w = (int)std::floor((x1 - m_x0) / kCell) + 1;
    m_h = (int)std::floor((z1 - m_z0) / kCell) + 1;
    auto cell = [&](const Vec3& p) { return clampCell((int)std::floor((p.z - m_z0) / kCell), m_h) * m_w + clampCell((int)std::floor((p.x - m_x0) / kCell), m_w); };
    for (int i = 0; i < (int)m_all.size(); ++i) if (m_all[(size_t)i].piece >= 0) m_of[(int)m_all[(size_t)i].kind].push_back(i);
    for (int k = 0; k < kMindPlaces; ++k) {
        Kind& c = m_cells[k];
        c.first.assign((size_t)(m_w * m_h) + 1, 0);
        for (int i : m_of[k]) ++c.first[(size_t)cell(m_all[(size_t)i].at) + 1];
        for (size_t i = 1; i < c.first.size(); ++i) c.first[i] += c.first[i - 1];
        std::vector<int> next(c.first.begin(), c.first.end() - 1);
        c.list.assign(m_of[k].size(), 0);
        for (int i : m_of[k]) c.list[(size_t)next[(size_t)cell(m_all[(size_t)i].at)]++] = i;
    }
    for (SoulSpot& s : m_all) s.stairs = s.piece >= 0 ? nearest(MindPlace::Stairs, s.at, 900.0f) : -1;
}

// Everybody has a favourite among those that are about as near: by the number, not by chance,
// so that the same person who asks from the same door gets the same bakery every morning.
int SoulGround::pick(const Ask& a) const {
    int best = -1;
    float most = 0.0f;
    // Near ones first: a full street of shops need not be gone through to its end.
    for (float r = std::min(a.most, 180.0f);; r = std::min(a.most, r * 2.2f)) {
        around(a.kind, a.from, r, [&](int i) {
            const SoulSpot& s = m_all[(size_t)i];
            if (a.shop >= 0 && s.shop != a.shop) return;
            if (a.piece >= 0 && s.piece != a.piece) return;
            const float d = lengthXZ(s.at - a.from);
            if (d < a.least || d > r) return;
            for (int k = 0; k < a.nots; ++k) if (a.not_[k] == i) return;
            if (a.hour >= 0.0f && !(s.left(a.hour) > a.stays)) return;
            const float w = (0.05f + unit(a.n, (uint32_t)i)) / (1.0f + a.pull * d / 120.0f);
            if (w > most) { most = w; best = i; }
        });
        if (best >= 0 || r >= a.most) return best;
    }
}

int SoulGround::nearest(MindPlace k, const Vec3& p, float most) const {
    int best = -1;
    float least = most;
    for (float r = std::min(most, 100.0f);; r = std::min(most, r * 2.5f)) {
        around(k, p, r, [&](int i) { const float d = lengthXZ(m_all[(size_t)i].at - p); if (d < least) { least = d; best = i; } });
        if ((best >= 0 && least <= r) || r >= most) return best;
    }
}

float SoulGround::way(int a, int b, SoulBy* by, float pace) const {
    if (by) *by = SoulBy::Foot;
    if (a == b || a < 0 || b < 0) return 0.02f;
    const SoulSpot &p = at(a), &q = at(b);
    const float d = metres(a, b), walk = 0.02f + d / (4300.0f * pace);
    if (p.piece == q.piece && d < 750.0f) return walk;
    // Down, wait, ride, up. Without stairs anywhere near, a bus does it, slower.
    const bool train = p.stairs >= 0 && q.stairs >= 0 && p.stairs != q.stairs;
    const float ends = train ? metres(a, p.stairs) + metres(b, q.stairs) : 320.0f;
    const float ride = (train ? 0.14f + d / 24000.0f : 0.17f + d / 13000.0f) + ends / (4300.0f * pace);
    if (p.piece == q.piece && walk <= ride) return walk;
    if (by) *by = train ? SoulBy::Train : SoulBy::Bus;
    return ride;
}

} // namespace pm
