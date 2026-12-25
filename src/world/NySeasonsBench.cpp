// The bench: finds who makes a thing, and has it made in the frame of its place.
#include "NySeasonsKit.h"
#include <cassert>

namespace pm {
namespace nyseason {
namespace {
thread_local int t_day = 0;
const Maker* const* all() {
    static const Maker* table[kSeasonItems] = {};
    static const bool ready = [] {
        for (const Makers& m : { winterMakers(), windowMakers(), squareMakers(), snowMakers(), springMakers(), summerMakers(), autumnMakers(),
                                 frightMakers(), feastMakers(), voteMakers() })
            for (size_t i = 0; i < m.count; ++i) table[(int)m.first[i].item] = &m.first[i];
        return true;
    }();
    (void)ready;
    return table;
}
}
int buildDay() { return t_day; }
}

const SeasonMake& seasonMake(SeasonItem i) {
    static const std::vector<SeasonMake> makes = [] {
        std::vector<SeasonMake> v(kSeasonItems);
        for (int q = 0; q < kSeasonItems; ++q) {
            const nyseason::Maker* m = nyseason::all()[q];
            assert(m);
            v[(size_t)q] = { m->name, m->layer, m->stands, m->onRoad, m->room };
        }
        return v;
    }();
    return makes[(size_t)i];
}

void seasonBuild(const SeasonPlace& p, NyPart& part, NyDetail& out, int day, bool rough) {
    nyseason::t_day = day;
    nyseason::Kit k(part, out, nystreet::Frame::turned(p.pos, p.yaw), rough);
    uint32_t rng = p.seed * 2654435761u ^ 0x5EA50u;
    if (!rng) rng = 1;
    for (int i = 0; i < 3; ++i) nystreet::rnd(rng);              // the first throws of near seeds are near each other
    nyseason::all()[(int)p.item]->make(k, p, rng);
}

bool seasonDaily(SeasonItem i) { return i == SeasonItem::Menorah || i == SeasonItem::Kinara || i == SeasonItem::YearFigures; }

float seasonRange(SeasonLayer l) {
    static const float r[kSeasonLayers] = { 900.0f, 165.0f, 100.0f, 52.0f, 90.0f, 70.0f, 42.0f, 60.0f };
    return r[(int)l];
}

} // namespace pm
