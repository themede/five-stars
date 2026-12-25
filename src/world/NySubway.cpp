// NySubway.cpp - the whole of the subway put together: five lines, thirty stations,
// their halls and the stairs in the pavement. What each is made of is in the other
// NySubway files; this one only says that they are there.
#include "NySubwayKit.h"
#include <algorithm>

namespace pm {
const std::vector<NyRect>& nysub::ground() {
    static const std::vector<NyRect> all = [] {
        std::vector<NyRect> v;
        const Way line = wayOf(kFifth), shuttle = wayOf(kShuttleLine), eighth = wayOf(kEighth);
        v.push_back(line.rect(-13.0f, -kLineEnd - 0.5f, 13.0f, kLineEnd + 0.5f));
        v.push_back(shuttle.rect(-11.5f, kX + 13.0f, 11.5f, 413.0f));
        v.push_back(eighth.rect(-13.0f, -kLineEnd - 0.5f, 13.0f, kLineEnd + 0.5f));
        for (int l : { (int)kCrosstown, (int)kNorthern }) {      // in pieces, along the bend
            const Way w = wayOf(l);
            const LineLook& q = lineOf(l);
            for (float s = q.s0 - 0.5f; s < q.s1; s += 40.0f) {
                const float e = std::min(s + 40.0f, q.s1 + 0.5f), a = middle(l, s), b = middle(l, e);
                v.push_back(w.rect(std::min(a, b) - 9.0f, s, std::max(a, b) + 9.0f, e));
            }
        }
        for (int i = kStations; i < stationCount(); ++i) {       // and the halls that lie across them
            const Hall h = hallOf(i);
            if (h.any && stationAt(i).layout == Layout::Deep) v.push_back(hallWay(i).rect(-h.half - 2.2f, h.s0 - 0.4f, h.half + 2.2f, h.s1 + 0.4f));
        }
        for (int i = kStations; i < stationCount(); ++i) {       // and the long stairs beyond the ends of their tubes
            const Station& t = stationAt(i);
            if (t.layout != Layout::Deep) continue;
            const float m = middle(t.line, t.mid + (float)t.end * t.half);
            v.push_back(wayOf(t.line).rect(m - 9.0f, std::min(t.mid, t.avenue), m + 9.0f, std::max(t.mid, t.avenue)));
        }
        v.insert(v.end(), behindGround().begin(), behindGround().end());
        return v;
    }();
    return all;
}

void buildNySubway(const NewYork&, const RoadNet&, NyDetail& out) {
    using namespace nysub;
    Kit k(out);
    for (int i = 0; i < kLines; ++i) layLine(k, i);
    for (int i = 0; i < stationCount(); ++i) { if (stationAt(i).layout == Layout::Deep) layDeep(k, i); else layStation(k, i); layHall(k, i); }
    for (const Stair& q : allStairs()) layStair(k, q);
    layTransfer(k);
    layBehind(k);
    k.finish();
    // Below them everything one stands on is a box of ours.
    out.vaults.insert(out.vaults.end(), ground().begin(), ground().end());
}
}
