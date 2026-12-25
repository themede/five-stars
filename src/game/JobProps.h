// =============================================================================
//  JobProps.h - what a job puts in the street, for the eye. See JobProp in Jobs.h.
//
//  Small things are models of the district, moved like its trains and boats. Cars
//  are drawn with the traffic's bodies and people as StandIns.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "Jobs.h"
#include "StandIns.h"
#include "../world/NyDetail.h"

namespace pm {

class Traffic;
class Renderer;

class JobProps : public NyMover {
public:
    JobProps();
    void show(const JobState& s);                        // once a frame, before update()
    void update(double seconds, float hour, const Vec3& eye) override;

    const std::vector<StandIn>& people() const { return m_people; }
    void drawCars(Renderer& gfx, const Traffic& traffic, const Vec3& eye, bool shadowPass) const;

private:
    enum { Parcel = 0, Paper, Crate, Gate, Tile, Table, Count };
    std::vector<JobProp> m_props;
    std::vector<StandIn> m_people;
    float m_damage = 0.0f;
};

} // namespace pm
