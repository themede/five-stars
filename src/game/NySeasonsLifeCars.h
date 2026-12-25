// =============================================================================
//  NySeasonsLifeCars.h - snow on the cars along the kerbs.
//
//  Which car stands where changes by the hour (CurbCars), so its snow cannot be
//  planned with the rest. The shape is taken from the model itself: what one sees
//  from straight above is what the snow falls on, so every one of the thirty-one has
//  its own bonnet, roof and boot under it, and a new model needs nothing here.
//
//      std::vector<SeasonPlace> kerbs = SeasonCarSnow::kerbs(curb);     // after curb.survey
//      seasons.park(kerbs);                                             // before seasons.init
//      life.cars = &carSnow;                                            // who sweeps a roof wants a car
//      each frame:  carSnow.update(curb, eye, seasons.cap(), day);      // after curb.update
//                   dressed.update(gfx, seasons, false, &carSnow.patches());
//
//  No device here: the patches go to NySeasonsRender with those of the seasons.
// =============================================================================
#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "../world/NySeasons.h"
#include "CurbCars.h"

namespace pm {

class SeasonCarSnow {
public:
    // The kerb places as places of the seasons: `seed` is the number of the CurbPlace.
    static std::vector<SeasonPlace> kerbs(const CurbCars& curb);

    void update(const CurbCars& curb, const Vec3& eye, float cap, int day);
    const std::vector<const SeasonPatch*>& patches() const { return m_out; }
    // Is there a car on this kerb place, with snow on it to be swept off?
    bool stands(uint32_t curbPlace) const;

    // The snow of one model, on its own axes. `wiped`: somebody has cleared the glass.
    static void shape(NyCarId id, bool wiped, bool rough, SimpleMeshData& out);

    struct Stats { int cars = 0, rebuilt = 0; size_t tris = 0; double microseconds = 0; };
    const Stats& stats() const { return m_stats; }
    static constexpr float kRange = 62.0f, kFine = 20.0f;          // metres

private:
    struct Row { SeasonPatch patch; uint64_t what = 0; int cars = 0; uint32_t frame = 0; };
    struct Loose { SeasonPatch patch; uint32_t frame = 0; };
    const SimpleMeshData& shapeOf(NyCarId id, bool wiped, bool rough);
    void put(SeasonPatch& to, NyCarId id, bool wiped, bool rough, const Mat4& at);

    const CurbCars* m_curb = nullptr;
    std::unordered_map<int, SimpleMeshData> m_shapes;
    std::unordered_map<int, std::unique_ptr<Row>> m_rows;          // by group of CurbCars
    std::vector<std::unique_ptr<Loose>> m_loose;
    std::vector<const SeasonPatch*> m_out;
    uint32_t m_frame = 0, m_next = 0x40000000u;                    // far above the numbers NySeasons gives its own
    float m_cap = 0;
    Stats m_stats;
};

} // namespace pm
