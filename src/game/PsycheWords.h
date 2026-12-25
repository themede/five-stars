// =============================================================================
//  PsycheWords.h - what they say about it.
//
//  Sheets: what has happened, what they are doing about it, which step of that, and who
//  may say it (a bit for each of the forty characters). A line of somebody's own goes
//  before one that anybody may say, and none is heard twice within a quarter of an hour.
//  {he} {him} {his} {He} are the one it happened to, or the player when it is about him.
//  Plain ASCII.
// =============================================================================
#pragma once
#include "Psyche.h"

namespace pm {

struct PsySheet { uint32_t when; PsyAct act; int step; uint64_t who; std::vector<const char*> lines; };       // when 0: whatever has happened
namespace psywho {
constexpr uint64_t bit(PsyKind k) { return 1ull << (int)k; }
template <class... R> constexpr uint64_t bit(PsyKind k, R... r) { return bit(k) | bit(r...); }
constexpr uint64_t kids = bit(PsyKind::Prankster, PsyKind::TimidChild);
constexpr uint64_t all = (1ull << kPsyKinds) - 1ull, any = all & ~kids;                                      // any: any grown person
// Three ways of talking, for what is said to somebody's face.
constexpr uint64_t rough = bit(PsyKind::Grump, PsyKind::Brawler, PsyKind::Hustler, PsyKind::Patriot, PsyKind::Rusher, PsyKind::Miser, PsyKind::Thief, PsyKind::OldSoldier, PsyKind::Weary, PsyKind::Busybody);
constexpr uint64_t soft = bit(PsyKind::Samaritan, PsyKind::Shy, PsyKind::Dreamer, PsyKind::Romantic, PsyKind::Lonely, PsyKind::Peacemaker, PsyKind::Generous, PsyKind::WideEyed, PsyKind::Coward, PsyKind::Hypochondriac, PsyKind::Superstitious, PsyKind::Poet);
}
constexpr uint32_t psyOn(PsyWhat w) { return 1u << (int)w; }
template <class... R> constexpr uint32_t psyOn(PsyWhat w, R... r) { return psyOn(w) | psyOn(r...); }

const std::vector<PsySheet>& psySheetsFright();          // PsycheWordsFright.cpp: guns, shots, cars on the pavement
const std::vector<PsySheet>& psySheetsCrowd();           // PsycheWordsCrowd.cpp: somebody down, a crash, a fight, a theft, a siren
const std::vector<PsySheet>& psySheetsPlayer();          // PsycheWordsPlayer.cpp: to him
const std::vector<PsySheet>& psySheetsOwn();             // PsycheWordsOwn.cpp: to themselves, with nothing the matter
const std::vector<PsySheet>& psySheetsKinds();           // PsycheWordsKinds.cpp: each character's own, whatever happens

class PsycheWords {
public:
    struct Line { const char* text; const PsySheet* sheet; };
    static const std::vector<Line>& lines();
    // -1: nobody has anything to say.
    static int pick(PsyWhat what, PsyAct act, int step, PsyKind who, float random, const std::map<uint32_t, double>& said, double now);
    static constexpr double kRest = 900.0;
};

} // namespace pm
