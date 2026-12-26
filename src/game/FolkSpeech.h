// =============================================================================
//  FolkSpeech.h - whose mouth moves. Only the people of StreetPeople have one that does.
//
//  Whoever has the floor in FolkPose's Talk and SitTalk, whoever shouts or telephones,
//  and whoever has a line over the head. folkMouth() is called for as long as they are
//  drawn; the mouth shuts by itself half a second after the last call.
// =============================================================================
#pragma once
#include <cmath>
#include <vector>
#include "CityEvents.h"
#include "FolkBody.h"
#include "Townsfolk.h"

namespace pm {

// The people as people, or null: `-oldfolk`, `-plainfolk`, or nothing to make them of.
inline StreetPeople* folkReal(const Townsfolk* town) { return town ? const_cast<Townsfolk*>(town)->people() : nullptr; }

// Who is drawn, where their head is, and how loud by what they do. FolkVoice: a line over somebody's head.
struct FolkFace  { Vec3 head; int look = -1; float says = 0.0f; };
struct FolkVoice { Vec3 head; float how = 0.7f; };

// 0 silent .. 1 at the top of the voice, `t` as folkPose() was given it. The turns are the ones talk() and sitTalk() take.
inline float folkSays(FolkAct act, float t, const FolkWho& who) {
    if (act == FolkAct::Talk || act == FolkAct::SitTalk) {
        const float turn = 0.5f + 0.5f * clampf(3.0f * folk::drift(t, (who.pair ? who.pair : who.seed) + 90, 5.5f, 0.8f), -1.0f, 1.0f);
        const float say = who.role ? 1.0f - turn : turn;
        return say > 0.55f ? 0.65f * say : 0.0f;
    }
    if (act == FolkAct::Call) return 0.55f * folk::spell(t, who.seed + 95, 9.0f, 0.55f, 0.4f);
    return 0.0f;
}
inline float eventSays(const EventPerson& p, double seconds) {
    if (p.settle < 0.5f) return 0.0f;
    if (p.pose == EventPose::Shout) return 1.0f;
    if (p.pose == EventPose::Cheer) return 0.6f;
    if (p.pose != EventPose::Folk) return 0.0f;
    FolkWho who;
    who.seed = p.seed; who.pair = p.seed & ~1u; who.role = (int)(p.seed & 1u);              // as eventPose() has them
    return folkSays(p.act, (float)std::fmod(seconds, 7200.0) + 10.0f * folk::unit(p.seed, 77), who);
}
inline void folkMouth(const Townsfolk* town, int look, float how) {
    if (how <= 0.05f || look < 0) return;
    if (StreetPeople* p = folkReal(town)) p->speak(look, std::min(how, 1.0f));
}

// Once a frame. A line is somebody's whose head is under it: the nearest, within an arm's length.
inline void folkMouths(const Townsfolk* town, const std::vector<FolkFace>& faces, const std::vector<FolkVoice>& voices) {
    if (!folkReal(town)) return;
    for (const FolkFace& f : faces) folkMouth(town, f.look, f.says);
    for (const FolkVoice& v : voices) {
        int look = -1;
        float best = 0.6f * 0.6f;
        for (const FolkFace& f : faces) {
            const Vec3 d = f.head - v.head;
            const float l = d.x * d.x + d.z * d.z + 0.1f * d.y * d.y;
            if (std::fabs(d.y) < 1.3f && l < best) { best = l; look = f.look; }
        }
        folkMouth(town, look, v.how);
    }
}

} // namespace pm
