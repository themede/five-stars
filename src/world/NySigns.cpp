// NySigns.cpp - reads the city, hangs the signs, keeps what the mover and the screens need.
#include "NySignsSpace.h"

namespace pm {
using namespace nysign;
namespace {
Props& props() { static Props p; return p; }
std::vector<CityScreenPanel>& screens() { static std::vector<CityScreenPanel> s; return s; }
} // namespace

NySignCount buildNySigns(const NewYork& city, NyDetail& out, float share) {
    props() = Props();
    screens().clear();
    SignSite c(city, out, props(), screens());
    c.share = share;
    c.space.read(city, out);
    hangScreens(c);                   // the largest first: they have the fewest places
    hangFronts(c);
    hangHigh(c);
    for (int i = 0; i < kBlinks && c.n.blinkers; ++i) c.props.only(Props::Blink, i);
    c.fine.into(out); c.mid.into(out); c.big.into(out); c.sky.into(out);
    c.n.screens = (int)screens().size();
    for (int i = 0; i < (int)trades().size(); ++i) c.n.trades += c.names.used(i) > 0;
    c.n.differentNames = (int)c.names.different();
    return c.n;
}

std::unique_ptr<NyMover> makeNySigns() { return signMover(std::move(props())); }
const std::vector<CityScreenPanel>& nySignScreens() { return screens(); }

} // namespace pm
