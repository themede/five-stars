// NySubwayPlan.cpp - the plan of each station: where its platforms are, where the
// stairs come through, how large the hall above is, and what colours it was given.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {

Rect2 boxOf(int i) {
    const Station& t = kStation[i];
    const float s0 = t.mid - t.half - kBoxEnd, s1 = t.mid + t.half + kBoxEnd;
    return t.layout == Layout::Single ? Rect2{ -t.wall, s0, kShuttleTrack + kReach, s1 } : Rect2{ -t.wall, s0, t.wall, s1 };
}

Behind behindOf(int i) {
    switch (kStation[i].layout) {
    case Layout::Vault:  return { true, 1, 5.3f, 8.3f, true };
    case Layout::Single: return { true, i == 6 ? -1 : 1, -5.0f, -2.6f, false };
    default:             return {};
    }
}

std::vector<Platform> platformsOf(int i) {
    const Station& t = kStation[i];
    float s0 = t.mid - t.half, s1 = t.mid + t.half;
    const Behind b = behindOf(i);                        // there the floor goes on to the end wall
    if (b.end > 0) s1 += kBoxEnd;
    if (b.end < 0) s0 -= kBoxEnd;
    if (t.layout == Layout::Single) return { { { -t.wall, s0, kShuttleTrack - kEdge, s1 }, 2 } };
    if (t.layout == Layout::Island) { const float h = spread(false, t.mid) - kEdge; return { { { -h, s0, h, s1 }, 3 } }; }
    return { { { -t.wall, s0, -kSpread - kEdge, s1 }, 2 }, { { kSpread + kEdge, s0, t.wall, s1 }, 1 } };
}

Hall hallOf(int i) {
    const Station& t = kStation[i];
    Hall h;
    const float c = crossing(t), reach_ = crossKerb(t) + 5.2f + kFlight + kLand, y = t.platformY();
    h.half = hallHalf(t.shuttle);
    const int rises = (int)std::ceil((kHallY - y) / 0.178f);
    auto flight = [&](float a0, float a1, float top, int dir, float run) {
        Flight f{ a0, a1, top, kHallY, y, run, 0.0f, dir, rises };
        const float whole = run * (float)(rises - 1);
        f.hole = std::min(whole, run * std::ceil(2.75f / ((kHallY - y) / (float)rises)));     // open until there is room for a head
        h.flights.push_back(f);
    };
    if (i == 6) { flight(-5.0f, -2.6f, boxOf(6).s0 - 0.2f - kTread * (float)(rises - 1), 1, kTread); return h; }
    h.any = true;
    if (t.shuttle) {
        h.s1 = c - (crossKerb(t) + 5.2f) - kFlight + 0.05f; h.s0 = boxOf(7).s1 - 3.6f;
        flight(-5.0f, -2.6f, boxOf(7).s1 + 0.2f + kTread * (float)(rises - 1), -1, kTread);
        h.gate1 = h.flights[0].top + 1.9f;
        return h;
    }
    const bool south = (t.corners & 3) != 0, north = (t.corners & 12) != 0;
    h.s0 = south ? c - reach_ - 0.1f : c - 9.2f;
    h.s1 = north ? c + reach_ + 0.1f : c + 9.2f;
    if (south) h.gate0 = c - 8.8f;
    if (north) h.gate1 = c + 8.8f;
    switch (t.layout) {
    case Layout::Island: flight(-0.8f, 0.8f, c - 1.0f, -1, kTread); flight(-0.8f, 0.8f, c + 1.0f, 1, kTread); break;
    case Layout::Vault: {
        const float run = 0.30f, top = boxOf(i).s1 + 1.5f + run * (float)(rises - 1);
        for (float e : { -1.0f, 1.0f }) flight(std::min(e * 5.3f, e * 8.3f), std::max(e * 5.3f, e * 8.3f), top, -1, run);
        break;
    }
    default: flight(t.wall - 1.6f, t.wall, c + 1.0f, 1, kTread); flight(-t.wall, -t.wall + 1.6f, c - 1.0f, -1, kTread);
    }
    return h;
}

const Look& lookOf(int i) {
    //  tile, frieze, accent, base, steel, floor, ceiling
    static const Look all[kStations] = {
        { Vec3(.60f, .58f, .50f), Vec3(.035f, .08f, .24f), Vec3(.62f, .40f, .06f), Vec3(.09f, .09f, .10f), Vec3(.05f, .10f, .22f), Vec3(.30f, .29f, .27f), Vec3(.50f, .49f, .45f) },
        { Vec3(.62f, .61f, .57f), Vec3(.30f, .045f, .04f), Vec3(.10f, .30f, .20f), Vec3(.13f, .05f, .04f), Vec3(.27f, .035f, .03f), Vec3(.27f, .26f, .25f), Vec3(.52f, .51f, .48f) },
        { Vec3(.55f, .56f, .52f), Vec3(.05f, .25f, .22f), Vec3(.66f, .60f, .42f), Vec3(.05f, .10f, .09f), Vec3(.06f, .24f, .21f), Vec3(.33f, .31f, .28f), Vec3(.48f, .49f, .47f) },
        { Vec3(.30f, .285f, .24f), Vec3(.11f, .14f, .07f), Vec3(.36f, .27f, .10f), Vec3(.05f, .05f, .045f), Vec3(.14f, .09f, .06f), Vec3(.16f, .15f, .13f), Vec3(.18f, .17f, .15f) },
        { Vec3(.58f, .50f, .36f), Vec3(.06f, .22f, .09f), Vec3(.62f, .56f, .38f), Vec3(.16f, .13f, .09f), Vec3(.05f, .15f, .07f), Vec3(.36f, .32f, .26f), Vec3(.60f, .47f, .31f) },
        { Vec3(.60f, .57f, .58f), Vec3(.20f, .06f, .26f), Vec3(.58f, .50f, .20f), Vec3(.08f, .05f, .09f), Vec3(.17f, .06f, .21f), Vec3(.29f, .28f, .29f), Vec3(.50f, .48f, .49f) },
        { Vec3(.60f, .59f, .54f), Vec3(.28f, .15f, .04f), Vec3(.60f, .56f, .46f), Vec3(.08f, .07f, .06f), Vec3(.30f, .16f, .04f), Vec3(.29f, .28f, .27f), Vec3(.48f, .47f, .44f) },
        { Vec3(.56f, .60f, .60f), Vec3(.05f, .22f, .34f), Vec3(.66f, .34f, .08f), Vec3(.05f, .07f, .09f), Vec3(.05f, .19f, .28f), Vec3(.29f, .29f, .29f), Vec3(.47f, .49f, .50f) } };
    return all[i];
}

Vec3 vaultAt(int i, float t, float s) {
    const Station& q = kStation[i];
    const float g = PI * t;
    return wayOf(q.shuttle).p(-q.wall * std::cos(g), q.platformY() + 2.1f + 5.2f * std::pow(std::max(std::sin(g), 0.0f), 0.85f), s);
}

}} // namespace pm::nysub
