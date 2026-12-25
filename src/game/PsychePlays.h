// =============================================================================
//  PsychePlays.h - small plans with a beginning, a turn and an end.
//
//  A play is a handful of beats for one or two people: the shy one who wants to say
//  hello, the boy who creeps up behind somebody, the man who has found a coin and stands
//  on it. Where a beat asks something of the other, the answer depends on who that is: a
//  beat may name a trait, and whoever has less of it takes the other way through.
//
//  A talk is a play of nothing but lines, for two who belong together in a certain way.
//  Both are interrupted by anything that matters more.
//
//      PsychePlays.cpp       the running of them
//      PsychePlaysSolo.cpp   those for one
//      PsychePlaysTwo.cpp    those with a stranger
//      PsycheTalks.cpp       talks: couples, families, friends, colleagues; after a fright; about him
// =============================================================================
#pragma once
#include <string>
#include "PsycheWords.h"

namespace pm {

enum class PsyAt : uint8_t { None = 0, Other, Ahead, Back, Low, Home, Up, Side, Away };      // Low: the ground a pace ahead; Home: where it began; Away: away from the other
struct PsyBeat {
    int      who = 0;                    // 0 the one it is about, 1 the other
    PsyDo    body = PsyDo::Stop;
    float    secs = 3.0f;
    PsyHand  hand = PsyHand::None;
    const char* text = "";
    PsyAt    at = PsyAt::None;
    float    room = 0.0f;                // when they go somewhere: how near, and the beat ends there
    PsyTrait asks = PsyTrait::Count;     // of the other; of oneself in a play for one
    float    least = 0.5f;               // with less of it than this ...
    int      or_ = -1;                   // ... it goes on there
    bool     ends = false;
};
struct PsyPlay {
    const char* name;
    uint64_t who;                        // whose it is
    int      needs;                      // 0 nobody, 1 a grown stranger, 2 anybody
    bool     stands;                     // only for somebody who stands; else for either
    std::vector<PsyBeat> beats;
};
const std::vector<PsyPlay>& psyPlaysSolo();
const std::vector<PsyPlay>& psyPlaysTwo();
const std::vector<PsyPlay>& psyPlays();                  // all of them

// How the plays are written down.
namespace psyplay {
inline float readIn(const char* t) { return 1.4f + 0.052f * (float)std::char_traits<char>::length(t); }
inline PsyBeat say(const char* t, PsyHand h = PsyHand::None, PsyAt at = PsyAt::Other) { PsyBeat b; b.text = t; b.hand = h; b.at = at; b.secs = readIn(t); return b; }
inline PsyBeat re(const char* t, PsyHand h = PsyHand::None) { PsyBeat b = say(t, h); b.who = 1; return b; }
inline PsyBeat act(PsyDo d, float secs, PsyAt at, const char* t = "", PsyHand h = PsyHand::None) { PsyBeat b; b.body = d; b.secs = secs; b.at = at; b.text = t; b.hand = h; return b; }
inline PsyBeat go(PsyAt at, float room, const char* t = "") { PsyBeat b = act(PsyDo::Gather, 14.0f, at, t); b.room = room; return b; }
inline PsyBeat ask(PsyBeat b, PsyTrait of, float least, int or_) { b.asks = of; b.least = least; b.or_ = or_; return b; }
inline PsyBeat end(PsyBeat b) { b.ends = true; return b; }
inline PsyBeat by(PsyBeat b) { b.who = 1; return b; }                    // the other does it
}

enum class PsyTalkOn : uint8_t { Any = 0, Fright, Sight, Rain, Night, HimGood, HimBad };
constexpr uint32_t psyTie(PsyTie t) { return 1u << (int)t; }
template <class... R> constexpr uint32_t psyTie(PsyTie t, R... r) { return psyTie(t) | psyTie(r...); }
// Lines by turns, the first one's first. A sign before a line is for the hands: ~ a shrug, > a point,
// ^ easy now, # a hand over the eyes, + an arm round, = hands on hips, ! a finger, @ the watch, & a clap.
struct PsyTalk { uint32_t ties; PsyTalkOn on; std::vector<const char*> lines; };
const std::vector<PsyTalk>& psyTalks();

} // namespace pm
