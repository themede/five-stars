// When the halls are full. One line of thought for each: who goes there, and what
// time they do.
#include "FolkPlan.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace {

float wrapHour(float h) { return h - 24.0f * std::floor(h / 24.0f); }
// A bump of people about an hour, `wide` hours to either side.
float about(float h, float at, float wide) {
    float d = std::fabs(wrapHour(h) - at);
    d = std::min(d, 24.0f - d);
    return smoothstep01(1.0f - d / wide);
}
// Between two hours, coming and going over half an hour.
float between(float h, float a, float b) {
    h = wrapHour(h);
    if (b > 24.0f && h < b - 24.0f) h += 24.0f;
    return saturate((h - a) * 2.0f) * saturate((b - h) * 2.0f);
}
float commute(float h) { return std::max(about(h, 8.4f, 1.9f), about(h, 17.8f, 2.3f)); }
// Anybody at all about: nobody much at four.
float awake(float h) { return between(h, 5.0f, 25.5f) * (0.35f + 0.65f * between(h, 6.5f, 23.0f)); }

} // namespace

FolkHall folkHallOf(const char* n) {
    static const struct { const char* part; FolkHall hall; } kNames[] = {
        // What nobody has business in comes first.
        { "tunnel", FolkHall::None }, { "Back room", FolkHall::None }, { "tairs to the", FolkHall::None }, { "Subway stairs", FolkHall::None }, { "Passage to", FolkHall::None },
        { "night gang", FolkHall::None }, { "Pump room", FolkHall::None }, { "COOPER GATE", FolkHall::None }, { "Coach ", FolkHall::None }, { "cells", FolkHall::None },
        { "jury room", FolkHall::None }, { "chambers", FolkHall::None }, { "stair tower", FolkHall::None }, { "high vaults", FolkHall::None }, { "ringers", FolkHall::None },
        { "triforium", FolkHall::None }, { "Oyster Rooms stair", FolkHall::None }, { "Court House, stair", FolkHall::None }, { "cellar", FolkHall::None }, { "carousel", FolkHall::None },
        { " hall", FolkHall::Count },                                 // decided below: a ticket hall, or not
        { "Harlan Terminal", FolkHall::Terminal }, { "Gate concourse", FolkHall::Terminal }, { "Waiting room", FolkHall::Terminal }, { "Platforms", FolkHall::Terminal }, { "Landing", FolkHall::Terminal },
        { "Oyster Rooms", FolkHall::Eatery }, { "Lunch room", FolkHall::Eatery }, { "Birch Room", FolkHall::Eatery },
        { "Observatory lounge", FolkHall::Lounge }, { "Cumulus Club", FolkHall::Bar }, { "Crow's Nest", FolkHall::Bar },
        { "Library", FolkHall::Library }, { "Treasures", FolkHall::Library }, { "Catalogue room", FolkHall::Library }, { "Reading room", FolkHall::Library }, { "Map room", FolkHall::Library },
        { "Exhibition room", FolkHall::Museum }, { "Museum", FolkHall::Museum }, { "St Aldric", FolkHall::Church }, { "Court House", FolkHall::Court }, { "Market", FolkHall::Market },
        { "Evening Lantern", FolkHall::Office }, { "lobby", FolkHall::Lobby }, { "lifts", FolkHall::Lobby }, { "arcade", FolkHall::Lobby }, { "Lift", FolkHall::Lobby } };
    if (std::strstr(n, "Museum, great hall")) return FolkHall::Museum;
    if (std::strstr(n, "glass hall")) return FolkHall::Museum;
    if (std::strstr(n, "Lift hall")) return FolkHall::Lobby;
    bool capitals = n[0] != 0;
    for (const char* c = n; *c && std::strcmp(c, " hall") != 0; ++c) if (*c >= 'a' && *c <= 'z') capitals = false;
    for (const auto& k : kNames)
        if (std::strstr(n, k.part)) { if (k.hall != FolkHall::Count) return k.hall; if (capitals) return FolkHall::Tickets; }
    // A platform is called by its station; anything else by its sign over the door.
    static const char* const kStops[] = { "ORCHARD ROW", "CATHEDRAL", "TERMINAL", "HAMILTON GREEN", "UPTOWN", "THIRD AVENUE" };
    for (const char* s : kStops) if (!std::strcmp(n, s)) return FolkHall::Subway;
    return FolkHall::Shop;
}

float folkCrowd(const FolkRoom& r, FolkJob job, float hour, float rain) {
    const float h = wrapHour(hour), dry = saturate(1.0f - 1.7f * rain);
    if (job == FolkJob::Busk || job == FolkJob::Listen) return 1.0f;          // they have times of their own
    const bool open = r.open(h);
    if (job == FolkJob::Work) return open ? 1.0f : 0.0f;
    if (!open) return 0.0f;
    const float meals = std::max({ 0.75f * about(h, 8.3f, 1.6f), about(h, 12.8f, 1.7f), 0.95f * about(h, 19.2f, 2.2f) });
    float f = 0.0f;
    switch (r.kind) {
    // The first and last trains are for a few; the rest is offices opening and shutting.
    case FolkHall::Subway: case FolkHall::Elevated:
        f = awake(h) * (0.24f + 0.70f * commute(h));
        if (r.kind == FolkHall::Elevated) f *= 0.55f + 0.45f * dry;
        break;
    case FolkHall::Tickets:  f = awake(h) * (0.16f + 0.55f * commute(h)); break;
    case FolkHall::Terminal: f = awake(h) * (0.34f + 0.60f * commute(h)); break;
    case FolkHall::Lobby:    f = between(h, 7.0f, 20.5f) * (0.22f + 0.45f * std::max(commute(h), about(h, 12.7f, 1.3f))); break;
    case FolkHall::Library:  f = 0.30f + 0.45f * about(h, 15.0f, 4.5f); break;
    case FolkHall::Museum:   f = 0.28f + 0.50f * about(h, 14.5f, 3.6f) + 0.15f * (1.0f - dry); break;
    case FolkHall::Church:   f = 0.10f + 0.40f * std::max(about(h, 8.0f, 1.2f), about(h, 18.0f, 1.4f)) + 0.12f * about(h, 13.0f, 3.0f); break;
    case FolkHall::Court:    f = 0.25f + 0.35f * std::max(about(h, 10.5f, 1.8f), about(h, 14.8f, 1.8f)); break;
    case FolkHall::Market:   f = 0.25f + 0.55f * std::max(about(h, 11.5f, 2.8f), about(h, 17.6f, 1.6f)); break;
    case FolkHall::Eatery:   f = 0.12f + 0.80f * meals; break;
    case FolkHall::Bar:      f = 0.10f + 0.80f * std::max(about(h, 21.8f, 4.2f), 0.5f * about(h, 18.0f, 1.5f)); break;
    case FolkHall::Gym:      f = 0.18f + 0.55f * std::max(about(h, 7.5f, 1.6f), about(h, 18.5f, 2.2f)); break;
    case FolkHall::Office:   f = 0.20f + 0.60f * between(h, 9.0f, 21.0f); break;
    case FolkHall::Lounge:   f = 0.22f + 0.50f * std::max(about(h, 15.0f, 3.5f), about(h, 20.5f, 2.0f)); break;
    case FolkHall::Park:     f = dry * between(h, 6.5f, 21.5f) * (0.20f + 0.55f * std::max(about(h, 15.5f, 4.5f), 0.7f * about(h, 12.7f, 1.4f))); break;
    case FolkHall::Plaza:    f = (0.25f + 0.75f * dry) * between(h, 7.0f, 23.0f) * (0.16f + 0.50f * std::max({ about(h, 12.8f, 1.8f), about(h, 17.8f, 2.0f), 0.6f * about(h, 8.6f, 1.2f) })); break;
    case FolkHall::Street:
        f = 0.10f + awake(h) * (0.38f + 0.52f * std::max({ commute(h), about(h, 12.9f, 2.0f), 0.85f * about(h, 20.0f, 3.5f), 0.7f * about(h, 15.5f, 3.0f) }));
        f *= 0.5f + 0.5f * dry;
        break;
    case FolkHall::Shop:
        switch (r.shop) {
        case ShopKind::Diner: case ShopKind::Pizza:   f = 0.12f + 0.75f * meals; break;
        case ShopKind::Bar:                           f = 0.10f + 0.80f * about(h, 22.0f, 4.5f); break;
        case ShopKind::Coffee: case ShopKind::Bakery: f = 0.20f + 0.60f * std::max(about(h, 8.4f, 1.9f), 0.7f * about(h, 15.0f, 2.2f)); break;
        case ShopKind::Laundry:                       f = 0.18f + 0.35f * std::max(about(h, 10.0f, 2.5f), about(h, 19.5f, 2.0f)); break;
        default:                                      f = 0.16f + 0.42f * std::max(about(h, 12.8f, 2.2f), about(h, 17.8f, 1.9f)); break;
        }
        f *= between(h, 5.0f, 26.5f) * 0.9f + 0.1f;
        break;
    default: break;
    }
    if (job == FolkJob::Sport) f = std::max(f, 0.5f * between(h, 9.0f, 20.0f) * dry);
    if (job == FolkJob::Pray) f *= 1.3f;
    return saturate(f);
}

float folkWalkers(const FolkRoom& r, float hour, float rain) {
    const float f = folkCrowd(r, FolkJob::Stand, hour, rain);
    switch (r.kind) {
    case FolkHall::Terminal: case FolkHall::Tickets: return saturate(1.25f * f);
    case FolkHall::Shop: case FolkHall::Eatery: case FolkHall::Bar: return 0.6f * f;
    case FolkHall::Church: return 0.5f * f;
    default: return f;
    }
}

bool FolkBusker::playing(double seconds, float hour, float rain, bool under) const {
    const float h = wrapHour(hour), v = saturate((h - 9.5f) * 2.0f) * saturate((22.0f - h) * 2.0f) * (under ? 1.0f : saturate(1.0f - 1.6f * rain));
    if (v < 0.25f) return false;
    if (on <= 0.0f || off <= 0.0f) return true;
    // The same clock and the same number as CitySound's, so the bow stops with the tune.
    uint32_t s = seed * 2654435761u;
    s ^= s >> 15; s *= 2246822519u;
    const double all = (double)on + (double)off;
    return std::fmod(seconds + (double)((float)(s >> 8) / 16777216.0f) * all, all) <= (double)on;
}

} // namespace pm
