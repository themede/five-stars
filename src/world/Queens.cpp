#include "QueensKit.h"

namespace pm {
namespace queenspart {
namespace {
struct Rides : NyMover {
    std::vector<std::unique_ptr<Ride>> all;
    void update(double seconds, float hour, const Vec3&) override {
        for (auto& r : all) r->pose(models, seconds, hour);
    }
};
}
}

void buildQueens(const NewYork& city, const RoadNet& net, NyDetail& out) {
    using namespace queenspart;
    const queens::Town town = queens::plan();
    const Here h{ city, net, town };
    for (auto piece : { bridge, railway, viaduct, yard, avenue, market, eating, homes, worship, repairs, stores, studios, fairground, graves,
        riverside, airfield }) piece(h, out);
    const std::vector<NyLabel> names = queens::labels();
    out.labels.insert(out.labels.end(), names.begin(), names.end());
}

std::unique_ptr<NyMover> makeQueens() {
    using namespace queenspart;
    auto m = std::make_unique<Rides>();
    for (auto make : { elTrains, goodsTrains, marketRide, workRides, parkRides, planes }) {
        m->all.push_back(make());
        m->all.back()->models(m->models);
    }
    return m;
}
} // namespace pm
