// =============================================================================
//  NyHarbour.h - the East River: the piers along Riverfront Walk, what is moored
//  at them, the city beyond on every side, and everything that sails or flies.
//
//  The promenade is at y = 0 and has an iron railing without a gap, so every
//  pier is a deck at kDeck, over the top of it, with six steps up.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
class RoadNet;

void buildNyHarbour(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeNyHarbour();

namespace nyharbour {
// Still water, as WaterSettings::level has it. Everything afloat hangs off this.
constexpr float kWater = -0.35f;
constexpr float kDeck  = 1.2f;                 // pier decks: over the promenade's railing
constexpr float kBed   = -11.4f;
constexpr float kPierX = 766.0f;               // where pier decks begin
constexpr float kBankX = kings::kBankX;              // the other bank's bulkhead
// The ferry's berths: two slips each side, one boat to a lane.
constexpr float kSlipZ = 14.0f, kBerthW = 847.0f, kBerthE = kBankX - 32.0f;
}
} // namespace pm
