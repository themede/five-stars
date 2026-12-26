// =============================================================================
//  WagonRiders.h - people on whatever has no cab: motorcycles, scooters, couriers'
//  bicycles, pedicabs, carriages, the step of a refuse lorry, the hatch of a truck.
//
//  The models have figures of sticks and balls for these (nywagon::Figure). Within
//  `reach` metres someone() puts one of the townsfolk in the same place: hips on the
//  saddle, hands on the bars wherever they are turned, feet on the pedals wherever they
//  have got to. The helmet stays the model's and goes where the head is.
//
//      begin(...)                 once a frame, before the wagons are placed
//      someone()                  given to NyWagonRender::update, EventWagons::show
//      draw(...)                  in every pass, as FolkDraw
// =============================================================================
#pragma once
#include <vector>
#include "Folk.h"
#include "Townsfolk.h"
#include "../world/NyWagon.h"

namespace pm {
class Renderer;

class WagonRiders {
public:
    const Townsfolk* town = nullptr;           // only one with StreetPeople: the old picture keeps its figures
    TownsfolkMoment  moment;
    void init(const HumanRig& mesh) { m_mesh = mesh; }
    void begin(double seconds, const FolkFrustum& view) { m_count = 0; m_seconds = seconds; m_view = view; }
    WagonSomeone someone();
    void draw(Renderer& gfx, bool shadowPass, bool shadowMap) const;
    size_t shown() const { return m_count; }

    float reach = 38.0f;

    // The pose alone, in the wagon's space and its metres; for tests too. Gives back the skull's middle.
    static Mat4 pose(const WagonSeat& seat, float scale, double seconds, FolkPose& out);

private:
    bool sit(const WagonSeat& seat, Mat4& hat, bool& bare);
    int  who(const WagonSeat& seat) const;
    struct Shown { int look; float away; bool seen; std::vector<Mat4> bones; };
    HumanRig m_mesh;
    FolkFrustum m_view;
    double m_seconds = 0.0;
    std::vector<Shown> m_shown;
    size_t m_count = 0;
    FolkPose m_pose;
};
} // namespace pm
