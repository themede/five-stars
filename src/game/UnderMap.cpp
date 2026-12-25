#include "UnderMap.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../world/NyUnder.h"
#include "../world/NyUnderWays.h"

namespace pm {
using namespace nysub;
namespace {
constexpr double kPace = 1.6;                         // metres a second, in a hurry
double depth(int station) { return 38.0 + (shaftOf(station).any ? 32.0 : 0.0); }       // stairs, the turnstile, the platform
float crow(const Vec3& a, const Vec3& b) { return std::fabs(a.x - b.x) + std::fabs(a.z - b.z); }          // round the blocks
const char* wayName(int service, int from, int to) {
    const bool up = stationAt(to).mid > stationAt(from).mid;
    return lineOf(services()[(size_t)service].line).ns ? (up ? "uptown" : "downtown") : up ? "east" : "west";
}
}

UnderRoute underRoute(const Vec3& from, const Vec3& to, const std::vector<int>& shut) {
    const int n = stationCount();
    UnderRoute best;
    best.onFoot = crow(from, to) / kPace;
    // From a station down here one is already in; else by the nearest stair of every place.
    std::vector<int> root((size_t)n), way((size_t)n, -1), back((size_t)n, -1);
    std::vector<double> in((size_t)n, 1e9), out((size_t)n, 1e9);
    for (int i = 0; i < n; ++i) root[(size_t)i] = UnderWays::root(i);
    for (int q = 0; q < (int)allStairs().size(); ++q) {
        if (std::find(shut.begin(), shut.end(), q) != shut.end()) continue;
        const Stair& s = allStairs()[(size_t)q];
        const size_t r = (size_t)root[(size_t)s.station];
        const double a = crow(s.mouth, from) / kPace, b = crow(s.mouth, to) / kPace;
        if (a < in[r]) { in[r] = a; way[r] = q; }
        if (b < out[r]) { out[r] = b; back[r] = q; }
    }
    if (from.y < -2.0f) {
        int here = -1; float d = 160.0f;
        for (int i = 0; i < n; ++i) {
            const Station& t = stationAt(i);
            const LineLook& l = lineOf(t.line);
            const float a = l.ns ? std::fabs(from.x - l.o.x) : std::fabs(from.z - l.o.z), s = std::max(std::fabs((l.ns ? from.z : from.x) - t.mid) - t.half, 0.0f);
            const float e = a + s + 2.0f * std::fabs(from.y - t.platformY());
            if (e < d) { d = e; here = i; }
        }
        if (here >= 0) { std::fill(in.begin(), in.end(), 1e9); in[(size_t)root[(size_t)here]] = -30.0; }
    }
    // The least time to stand on a platform of each place; what brought one there.
    struct Step { double at = 1e9; UnderLeg by; int before = -1; bool done = false; };
    std::vector<Step> v((size_t)n);
    for (int i = 0; i < n; ++i) if (root[(size_t)i] == i && in[(size_t)i] < 1e8) v[(size_t)i].at = in[(size_t)i] + depth(i);
    for (;;) {
        int at = -1;
        for (int i = 0; i < n; ++i) if (!v[(size_t)i].done && v[(size_t)i].at < 1e8 && (at < 0 || v[(size_t)i].at < v[(size_t)at].at)) at = i;
        if (at < 0) break;
        v[(size_t)at].done = true;
        const bool fresh = v[(size_t)at].before < 0;
        for (int k = 0; k < (int)services().size(); ++k) {
            if (!running(k)) continue;
            const std::vector<int>& stops = services()[(size_t)k].stops;
            for (int a : stops) {
                if (root[(size_t)a] != at) continue;
                for (int b : stops) {
                    if (b == a) continue;
                    const double ride = rideSeconds(k, a, b);
                    if (ride < 0) continue;
                    const double t = v[(size_t)at].at + (fresh ? 0.0 : 40.0) + 0.5 * headway(k) + ride;
                    Step& s = v[(size_t)root[(size_t)b]];
                    if (s.done || t >= s.at) continue;
                    s.at = t; s.before = at;
                    const int i = (int)(std::find(stops.begin(), stops.end(), a) - stops.begin()), j = (int)(std::find(stops.begin(), stops.end(), b) - stops.begin());
                    s.by = { k, a, b, j > i ? stops.back() : stops.front(), std::abs(j - i), ride };
                }
            }
        }
    }
    double least = 1e9;
    int end = -1;
    for (int i = 0; i < n; ++i) if (v[(size_t)i].before >= 0 && out[(size_t)i] < 1e8 && v[(size_t)i].at + depth(i) + out[(size_t)i] < least) { least = v[(size_t)i].at + depth(i) + out[(size_t)i]; end = i; }
    if (end < 0) return best;
    best.any = true; best.seconds = least; best.out = back[(size_t)end]; best.after = crow(allStairs()[(size_t)best.out].mouth, to);
    int i = end;
    for (int guard = 0; guard < n && v[(size_t)i].before >= 0; ++guard) { best.legs.push_back(v[(size_t)i].by); i = v[(size_t)i].before; }
    std::reverse(best.legs.begin(), best.legs.end());
    best.in = way[(size_t)i];
    return best;
}

std::string underRouteLine(const UnderRoute& r) {
    if (!r.any) return "";
    std::string s;
    for (const UnderLeg& l : r.legs) {
        if (!s.empty()) s += ", then ";
        s += std::string(services()[(size_t)l.service].letter) + " " + wayName(l.service, l.from, l.to) + " to " + stationAt(l.to).name;
    }
    char t[64];
    std::snprintf(t, sizeof t, "   %d min   (on foot %d)", std::max(1, (int)(r.seconds / 60.0 + 0.5)), std::max(1, (int)(r.onFoot / 60.0 + 0.5)));
    return s + t;
}
std::string underRouteNext(const UnderRoute& r, int station, int train, double seconds) {
    if (!r.any || station < 0) return "";
    char t[128];
    if (train >= 0) {                                     // aboard: the leg he is on, if it is one of ours
        for (size_t i = 0; i < r.legs.size(); ++i) {
            const UnderLeg& l = r.legs[i];
            if (l.service != serviceOf(train)) continue;
            const std::vector<int>& v = services()[(size_t)l.service].stops;
            const int a = (int)(std::find(v.begin(), v.end(), station) - v.begin()), b = (int)(std::find(v.begin(), v.end(), l.to) - v.begin());
            const int bound = lastStation(seconds, train);
            const bool up = stationAt(bound).mid > stationAt(station).mid;
            if (a != b && (stationAt(l.to).mid > stationAt(station).mid) != up) { std::snprintf(t, sizeof t, "the wrong way: get off and cross over"); return t; }
            const int stops = std::abs(a - b);
            if (!stops) std::snprintf(t, sizeof t, i + 1 < r.legs.size() ? "get off here, change for the %s" : "get off here", i + 1 < r.legs.size() ? services()[(size_t)r.legs[i + 1].service].letter : "");
            else std::snprintf(t, sizeof t, "get off at %s, %d stop%s", stationAt(l.to).name, stops, stops == 1 ? "" : "s more");
            return t;
        }
        return "";
    }
    for (const UnderLeg& l : r.legs)
        if (UnderWays::root(l.from) == UnderWays::root(station)) {
            std::snprintf(t, sizeof t, "take the %s %s to %s", services()[(size_t)l.service].letter, wayName(l.service, l.from, l.to), stationAt(l.to).name);
            return t;
        }
    return "";
}

} // namespace pm
