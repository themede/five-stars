// =============================================================================
//  SpotCrowd.h - people for the places that only say where somebody belongs: turns
//  the plain lists of Halcyon Shore (NyShoreSpots.h) into the bodies of
//  CityEventsDraw, near the eye only. Who has a spot changes every twenty minutes of
//  the clock, and nobody comes or goes while the eye is close to them.
// =============================================================================
#pragma once
#include <string_view>
#include <unordered_map>
#include <vector>
#include "CityEvents.h"
#include "../world/KingsInSpots.h"
#include "../world/NyShoreSpots.h"
#include "../world/NyVenueSpots.h"

namespace pm {

class SpotCrowd {
public:
    float reach = 58.0f, sure = 22.0f;

    void shore(const Vec3& eye, float hour, float rain, float seconds, std::vector<EventPerson>& out) {
        if (eye.x < 2600.0f || eye.z > -450.0f) { m_who.clear(); return; }
        const std::vector<ShoreSpot>& all = shoreSpots();
        const int turn = (int)(hour * 3.0f);
        for (size_t i = 0; i < all.size(); ++i) {
            const ShoreSpot& s = all[i];
            const float away = lengthXZ(s.pos - eye);
            if (away > reach) { m_who.erase((int)i); continue; }
            FolkAct act;
            if (!actOf(s, (uint32_t)i, act)) continue;
            auto got = m_who.find((int)i);
            if (got == m_who.end() || (got->second.turn != turn && away > sure)) {
                const uint32_t h = stir((uint32_t)i * 7919u + (uint32_t)turn);
                const bool open = s.from <= s.to ? hour >= s.from && hour < s.to : hour >= s.from || hour < s.to;
                Who w;
                w.turn = turn; w.seed = h;
                w.here = open && (float)(h >> 8) / 16777216.0f < s.share * (1.0f - 0.8f * saturate(rain));
                got = m_who.insert_or_assign((int)i, w).first;
            }
            if (!got->second.here) continue;
            EventPerson p;
            p.pos = s.pos; p.yaw = s.yaw; p.act = act; p.seed = got->second.seed;
            if (s.sit > 0.0f) p.fit.seat = s.sit;
            if (s.does == ShoreDoes::Watch && std::fmod(seconds + (float)(got->second.seed & 31u), 32.0f) < 3.0f) p.pose = EventPose::Cheer;
            out.push_back(p);
        }
        // And those who stroll, back and forth, each at their own pace.
        const float busy = (hour < 9.0f ? 0.1f : hour < 11.0f ? 0.5f : hour < 23.0f ? 1.0f : 0.3f) * (1.0f - 0.8f * saturate(rain));
        const std::vector<ShoreLane>& lanes = shoreLanes();
        for (size_t l = 0; l < lanes.size(); ++l) {
            const ShoreLane& w = lanes[l];
            float whole = 0.0f;
            for (size_t k = 1; k < w.at.size(); ++k) whole += lengthXZ(w.at[k] - w.at[k - 1]);
            if (whole < 6.0f) continue;
            const int n = (int)(whole * 0.1f * w.share * busy * kStroll);
            for (int i = 0; i < n; ++i) {
                const uint32_t h = stir((uint32_t)(l * 977u + (size_t)i) + 31u);
                const float pace = 0.85f + 0.55f * (float)(h & 255u) / 255.0f;
                const float gone = seconds * pace + whole * 2.0f * (float)(h >> 8 & 1023u) / 1024.0f;
                float s = std::fmod(gone, whole * 2.0f);
                const bool home = s > whole;
                if (home) s = whole * 2.0f - s;
                size_t k = 1;
                float leg = lengthXZ(w.at[1] - w.at[0]);
                while (k + 1 < w.at.size() && s > leg) { s -= leg; ++k; leg = lengthXZ(w.at[k] - w.at[k - 1]); }
                const Vec3 a = w.at[k - 1], b = w.at[k];
                const Vec3 way = normalizeSafe(Vec3(b.x - a.x, 0, b.z - a.z), Vec3(0, 0, 1)) * (home ? -1.0f : 1.0f);
                // Keep to the right, so that those who meet pass.
                const float side = w.half * (0.12f + 0.8f * (float)(h >> 18 & 255u) / 255.0f);
                const Vec3 at = a + (b - a) * (leg > 0.0f ? std::min(1.0f, s / leg) : 0.0f) + Vec3(way.z, 0, -way.x) * side;
                if (lengthXZ(at - eye) > reach) continue;
                EventPerson p;
                p.pos = at; p.yaw = std::atan2(way.x, way.z); p.seed = h;
                p.pose = EventPose::Walk; p.speed = pace; p.travel = gone;
                out.push_back(p);
            }
        }
    }

    // The twenty places of NyVenue: whoever is on the same floor or near it.
    void venues(const Vec3& eye, float hour, float seconds, std::vector<EventPerson>& out) {
        const int turn = (int)(hour * 2.0f);
        int i = -1;
        for (const NyVenueSpot& s : kNyVenueSpots) {
            ++i;
            const Vec3 at(s.x, s.y, s.z);
            if (std::fabs(s.x - eye.x) > 40.0f || std::fabs(s.z - eye.z) > 40.0f || std::fabs(s.y + 1.6f - eye.y) > 6.0f) { if (!m_in.empty()) m_in.erase(i); continue; }
            auto got = m_in.find(i);
            if (got == m_in.end() || (got->second.turn != turn && lengthXZ(at - eye) > 14.0f)) {
                const bool late = s.venue == NyVenue::NightClub || s.venue == NyVenue::Comedy, roof = s.venue == NyVenue::RoofBar || s.venue == NyVenue::Lanes || s.venue == NyVenue::DimSum;
                const bool open = late ? hour >= 19.0f || hour < 4.0f : roof ? hour >= 11.0f || hour < 2.0f : s.venue == NyVenue::Radio || s.venue == NyVenue::PressHall || s.venue == NyVenue::Laundromat ? true : hour >= 8.0f && hour < 22.0f;
                Who w;
                w.turn = turn; w.seed = stir((uint32_t)i * 6151u + 17u + (s.act == NyVenueAct::Work ? 0u : (uint32_t)turn * 131u));
                w.here = open && (s.act == NyVenueAct::Work || (w.seed >> 9 & 15u) < 11u);
                got = m_in.insert_or_assign(i, w).first;
            }
            if (!got->second.here) continue;
            const uint32_t h = got->second.seed;
            EventPerson p;
            p.pos = at; p.yaw = s.yaw; p.seed = h;
            switch (s.act) {
            case NyVenueAct::Sit:  p.act = (h & 3u) == 0 ? FolkAct::SitPhone : (h & 3u) == 1 ? FolkAct::SitTalk : FolkAct::Sit; break;
            case NyVenueAct::Work: p.act = FolkAct::Counter; break;
            case NyVenueAct::Look: p.act = (h & 3u) == 0 ? FolkAct::Pockets : FolkAct::Gaze; break;
            case NyVenueAct::Dance:
                p.act = FolkAct::Dance;
                p.yaw += 0.7f * std::sin(seconds * 1.1f + (float)(h & 63u));
                break;
            default: p.act = (h & 1u) ? FolkAct::Talk : FolkAct::Stand; break;
            }
            out.push_back(p);
        }
    }

    // Whoever is in at the shops, yards and halls of Kings: KingsInSpots.h, by the same rules.
    void kings(const Vec3& eye, float hour, float seconds, std::vector<EventPerson>& out) {
        const int turn = (int)(hour * 2.0f);
        int i = -1;
        for (const KingsInSpot& s : kKingsInSpots) {
            ++i;
            const Vec3 at(s.x, s.y, s.z);
            if (std::fabs(s.x - eye.x) > 40.0f || std::fabs(s.z - eye.z) > 40.0f || std::fabs(s.y + 1.6f - eye.y) > 6.0f) { if (!m_kings.empty()) m_kings.erase(i); continue; }
            auto got = m_kings.find(i);
            if (got == m_kings.end() || (got->second.turn != turn && lengthXZ(at - eye) > 14.0f)) {
                const std::string_view place = kKingsInPlaces[s.place];
                const bool late = place == "bar" || place == "music" || place == "pizza" || place == "boarding" || place == "empty";
                const bool school = place == "school", child = school || place == "pool";
                const bool open = late ? hour >= 11.0f || hour < 2.0f : school ? hour >= 8.0f && hour < 15.5f : hour >= 8.0f && hour < 20.0f;
                Who w;
                w.turn = turn; w.seed = stir((uint32_t)i * 7349u + 91u + (s.act == KingsInAct::Work ? 0u : (uint32_t)turn * 131u));
                w.here = open && (s.act == KingsInAct::Work || (w.seed >> 9 & 15u) < 11u);
                w.child = child && s.act != KingsInAct::Work;
                got = m_kings.insert_or_assign(i, w).first;
            }
            if (!got->second.here) continue;
            const uint32_t h = got->second.seed;
            EventPerson p;
            p.pos = at; p.yaw = s.yaw; p.seed = h;
            if (got->second.child) {
                static const char* const kids[] = { "a girl of six", "a boy of seven", "a schoolgirl", "a schoolboy", "a stout boy", "a very small one" };
                p.member = kids[(h >> 5) % 6u];
            }
            switch (s.act) {
            case KingsInAct::Sit:  p.act = (h & 3u) == 0 && !got->second.child ? FolkAct::SitPhone : (h & 3u) == 1 ? FolkAct::SitTalk : FolkAct::Sit; break;
            case KingsInAct::Work: p.act = FolkAct::Counter; break;
            case KingsInAct::Look: p.act = (h & 3u) == 0 ? FolkAct::Pockets : FolkAct::Gaze; break;
            case KingsInAct::Dance:
                p.act = FolkAct::Dance;
                p.yaw += 0.7f * std::sin(seconds * 1.1f + (float)(h & 63u));
                break;
            default: p.act = (h & 1u) ? FolkAct::Talk : FolkAct::Stand; break;
            }
            out.push_back(p);
        }
    }

private:
    static constexpr float kStroll = 2.0f;       // more of them than the plan's one in ten metres
    struct Who { int turn = 0; uint32_t seed = 1; bool here = false, child = false; };
    std::unordered_map<int, Who> m_who;
    std::unordered_map<int, Who> m_in, m_kings;

    static uint32_t stir(uint32_t h) { h ^= h >> 16; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; return h ^ h >> 16; }
    static bool actOf(const ShoreSpot& s, uint32_t i, FolkAct& act) {
        const uint32_t h = stir(i + 5u) & 3u;
        if (s.sit > 0.0f) { act = h == 0 ? FolkAct::SitPhone : h == 1 ? FolkAct::SitTalk : FolkAct::Sit; return true; }
        switch (s.does) {
        case ShoreDoes::Sunbathe: case ShoreDoes::Bathe: case ShoreDoes::Volley: return false;       // no pose for these
        case ShoreDoes::Queue: act = h == 0 ? FolkAct::Phone : h == 1 ? FolkAct::ArmsFolded : FolkAct::Wait; return true;
        case ShoreDoes::Eat:   act = FolkAct::Cup; return true;
        case ShoreDoes::Sell: case ShoreDoes::Serve: act = FolkAct::Counter; return true;
        case ShoreDoes::Guard: act = FolkAct::OnHips; return true;
        case ShoreDoes::Lean:  act = FolkAct::Lean; return true;
        case ShoreDoes::Watch: act = h == 0 ? FolkAct::Photo : FolkAct::Gaze; return true;
        default: act = h == 0 ? FolkAct::Talk : h == 1 ? FolkAct::Pockets : FolkAct::Stand; return true;
        }
    }
};

} // namespace pm
