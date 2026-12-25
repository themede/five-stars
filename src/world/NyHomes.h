// =============================================================================
//  NyHomes.h - places to live in New York and Kings, and what stands in them.
//
//    NyHomesPlan     where each is, its rooms, the places for furniture (no renderer)
//    NyHomesThings   the catalogue: names, prices, measures (no renderer)
//    NyHomesBeds, ...Tables, ...Lights, ...Pictures, ...Pleasures   the furniture
//    NyHomesBuild    walls, windows, floors      NyHomesFittings   kitchens, baths, stairs
//    NyHomesHigh     the five on roofs           NyHomesLow        the three on the ground
//    NyHomesMove     furniture as it stands, fish, trains, records
//
//  The homes are still geometry like any part. The furniture is an NyMover: one model
//  for each thing in each colour, drawn wherever src/game/Homes says it stands.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"
#include "NyHomesPlan.h"
#include "NyHomesThings.h"

namespace pm {
// The sites were chosen clear of every other part; test_ny_homes holds them to it.
void buildNyHomes(NyDetail& out);

Mat4 homePlacedAt(const HomePlaced& p);
// What it takes up, for whoever walks. Rugs and pictures take up nothing.
void homePlacedSolids(const HomePlaced& p, std::vector<NewYork::Solid>& out);

struct HomeFurniture : NyMover {
    HomeFurniture();
    // What stands where. Cheap to call when nothing changed.
    void set(const std::vector<HomePlaced>& all) { m_all = all; }
    const std::vector<HomePlaced>& all() const { return m_all; }
    // Which of them play: the record turns. -1: none.
    int playing = -1;
    void update(double seconds, float hour, const Vec3& eye) override;
    // The lights of the lamps standing there, for the engine's list.
    void lights(std::vector<CityLamp>& out) const;
    int  model(int thing, int look) const;       // its place in `models`, before they went to the renderer or after
private:
    std::vector<HomePlaced> m_all;
    std::vector<int> m_first;                    // of each thing: its first look
    int m_fish = 0, m_train = 0, m_record = 0, m_hands = 0, m_pendulum = 0, m_lava = 0;
};
std::unique_ptr<HomeFurniture> makeNyHomes();

// One thing by itself, for a picture or a measuring rod.
void drawHomeThing(int thing, int look, NyPart& to, NyDetail& solids);

} // namespace pm
