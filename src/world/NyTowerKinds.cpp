// Stands in for the kinds that are not written yet.
#include "NyTowerKit.h"
namespace pm { namespace nytower {
namespace {
void plans(const TowerAt& t, std::vector<TowerStoreyPlan>& all) { kOffices.plans(t, all); }
void ground(Storey& k) { kOffices.ground(k); }
void floor_(Storey& k) { kOffices.floor(k); }
}
#define LATER(name) const KindRule name = { plans, ground, floor_ };
 LATER(kTrading) LATER(kGrandHotel) LATER(kCheapHotel) LATER(kNewspaper) LATER(kLawFirm) LATER(kStudio) LATER(kHospital) LATER(kGrandFlats) LATER(kPlainFlats) LATER(kLofts) LATER(kSite)
} }
