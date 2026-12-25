// =============================================================================
//  TalesProps.h - what the side stories put into the city, for the eye. See TaleProp.
//
//  Built like StoryProps: things are models of the district; cars borrow the traffic's
//  bodies. People are handed over as the city events' own people, so that they stand,
//  wipe a counter or walk with real limbs: append people() to what EventsDraw is given.
// =============================================================================
#pragma once
#include <vector>
#include "CityEvents.h"
#include "Tales.h"
#include "../world/NyDetail.h"

namespace pm {

class Traffic;
class Renderer;

class TaleProps : public NyMover {
public:
    TaleProps();
    // Once a frame, before update(): `busy` false hides the marks over people's heads.
    void show(const TaleState& s, float dt);
    void update(double seconds, float hour, const Vec3& eye) override;

    const std::vector<EventPerson>& people() const { return m_people; }
    void drawCars(Renderer& gfx, const Traffic& traffic, const Vec3& eye, bool shadowPass) const;      // in TalesPropsCars.cpp

    static FolkAct act(const std::string& name);          // of the script's word for it
private:
    struct Walker { int look = -1; Vec3 pos; float travel = 0.0f, speed = 0.0f; bool seen = false; };
    std::vector<TaleProp> m_props;
    std::vector<EventPerson> m_people;
    std::vector<Walker> m_walkers;                        // how far each of them has gone: their feet come from it
};

} // namespace pm
