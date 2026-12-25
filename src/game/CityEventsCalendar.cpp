// What is on, and when: a year of 365 days that comes round, a few events on each.
#include "CityEventsStage.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
using namespace cityevent;

const EventInfo& cityEventInfo(CityEventKind k) {
    //  closing, building, running, clearing: hours long; then when it may start to run.
    static const EventInfo all[kCityEventKinds] = {
        { "The Harvest Parade", "Bands, floats and four balloons as big as houses come down the avenue.", EventPlay::Follow, 1, 12.0f, "hold a rope of the balloon", "The balloon captain shook your hand.", 60, { .5f, 1.2f, 5.0f, .8f }, 9.5f, 12.0f },
        { "A street fair", "Stalls kerb to kerb, a stage and a tower with a bell on it.", EventPlay::Timing, 1, 0.0f, "strike the pad", "The bell rang. The bear is yours.", 25, { .5f, 1.2f, 5.0f, .9f }, 10.0f, 14.0f },
        { "A film shoot", "Lamps, rails and a camera on a crane. They are one walker short.", EventPlay::Cue, 1, 0.0f, "stand on the mark", "Cut! They are keeping that one.", 80, { .5f, 1.3f, 4.0f, .8f }, 9.0f, 18.0f },
        { "A burst water main", "Water stands over the roofs and the crew cannot be at both valves.", EventPlay::Visit, 2, 4.0f, "turn the valve", "The water fell back into the ground.", 55, { .4f, .5f, 3.6f, 1.0f }, 7.0f, 16.0f },
        { "A steam pipe has blown", "The street is white with steam. Somebody should put cones round the hole.", EventPlay::Carry, 4, 0.0f, "take a cone", "Nobody will walk into that now.", 40, { .4f, .4f, 3.6f, 1.0f }, 6.5f, 17.0f },
        { "A house on fire", "Everyone is out and on the pavement. The brigade has a hose to spare.", EventPlay::Aim, 1, 10.0f, "take the hose", "The fire is out, and the cat was at a neighbour's all along.", 90, { .3f, .5f, 3.4f, 1.0f }, 8.0f, 18.5f },
        { "A water tank goes up", "Four tons of cedar to be swung on to a roof. The man on the hook needs a signal.", EventPlay::Timing, 3, 0.0f, "signal the crane", "Down on its feet, to the inch.", 65, { .5f, 1.0f, 4.0f, .9f }, 8.0f, 13.0f },
        { "The Four Bridges Marathon", "They have twenty miles in their legs and want water.", EventPlay::Timing, 5, 0.0f, "hold out a cup", "Five runners owe you their last mile.", 45, { .5f, 1.0f, 4.4f, .8f }, 8.5f, 10.0f },
        { "A march for more benches", "They want benches, longer lunches and trains at night.", EventPlay::Visit, 4, 1.4f, "ask for a signature", "Four more names. The mayor will need a chair.", 30, { .5f, .8f, 4.0f, .6f }, 11.0f, 16.0f },
        { "The farmers' market", "Apples, bread and pumpkins straight off the lorry, if somebody unloads it.", EventPlay::Carry, 3, 0.0f, "take a crate", "Have a bag of apples, and thank you.", 35, { .5f, 1.0f, 5.0f, .8f }, 7.5f, 9.0f },
        { "Fireworks over the river", "From a barge, for as long as the powder lasts.", EventPlay::Timing, 1, 0.0f, "press the button for the last one", "You set the river alight.", 30, { .3f, 1.0f, 1.6f, .5f }, 20.4f, 20.8f },
        { "A ball game in the park", "The away side is short of a batter.", EventPlay::Timing, 1, 0.0f, "swing the bat", "Over the trees. They are still looking for the ball.", 35, { .2f, .6f, 4.0f, .5f }, 11.0f, 15.0f },
        { "A wedding", "Flowers up the steps and a carriage at the kerb.", EventPlay::Timing, 1, 0.0f, "throw the rice", "The bride laughed. There is rice in your shoes.", 20, { .5f, .8f, 3.0f, .6f }, 11.0f, 15.0f },
        { "A power cut", "Three streets are dark and the lamps are out. The fault is in one of three boxes.", EventPlay::Visit, 3, 2.0f, "reset the relay", "The windows came back one by one.", 70, { .2f, .2f, 3.8f, .4f }, 17.8f, 18.8f },
        { "The first snow", "It lies on the lawns since the morning and somebody has brought a hat.", EventPlay::Visit, 3, 3.0f, "roll a snowball", "He needs a name.", 20, { .2f, .8f, 6.0f, .8f }, 9.0f, 11.0f },
        { "Lantern night at the fair", "The rides stay open late and paper lanterns go up over the beach.", EventPlay::Visit, 3, 1.6f, "light a lantern", "There they go, over the sea.", 25, { .3f, 1.0f, 3.4f, .6f }, 18.5f, 19.2f },
    };
    return all[(int)k];
}

namespace {
// How much a day calls for an event of a kind; 0: not on such a day.
float call(CityEventKind k, int week, int year) {
    const bool free = week >= 5, warm = year >= 105 && year < 280, cold = year < 75 || year >= 320;
    switch (k) {
    case CityEventKind::StreetFair:    return warm && free ? 1.4f : 0.0f;
    case CityEventKind::FarmersMarket: return year >= 70 && year < 330 && (week == 2 || week == 5) ? 2.0f : 0.0f;
    case CityEventKind::BallGame:      return year >= 95 && year < 285 ? (free ? 1.6f : .3f) : 0.0f;
    case CityEventKind::Wedding:       return free ? 1.2f : .12f;
    case CityEventKind::FairNight:     return year >= 145 && year < 265 && (week == 4 || week == 5) ? 2.2f : 0.0f;
    case CityEventKind::Fireworks:     return warm && week == 5 ? .5f : 0.0f;
    case CityEventKind::FilmShoot:     return free ? .4f : 1.0f;
    case CityEventKind::Protest:       return .7f;
    case CityEventKind::CraneLift:     return free ? .1f : .8f;
    case CityEventKind::SteamPipe:     return cold ? 1.2f : .4f;
    case CityEventKind::WaterMain:     return cold ? .9f : .5f;
    case CityEventKind::HouseFire:     return cold ? .7f : .4f;
    case CityEventKind::PowerCut:      return year >= 170 && year < 240 ? .9f : .25f;
    default: return 0.0f;                                   // the great days have a date
    }
}
}

bool CityEvents::clash(const EventSite& a, const EventSite& b) const {
    const float gap = 25.0f;
    if (a.area.x0 - gap < b.area.x1 && b.area.x0 - gap < a.area.x1 && a.area.z0 - gap < b.area.z1 && b.area.z0 - gap < a.area.z1) return true;
    // Two closures at one crossing would leave a street with no way out.
    for (int i : a.links) for (int k : b.links) {
        const RoadLink& p = m_ground.net().link(i), &q = m_ground.net().link(k);
        if (p.a == q.a || p.a == q.b || p.b == q.a || p.b == q.b) return true;
    }
    return false;
}

std::vector<EventPlan> CityEvents::dayPlan(int day) const {
    const int year = ((day % 365) + 365) % 365, week = ((day % 7) + 7) % 7, age = (day - year) / 365;
    uint32_t rng = mix(m_seed, (uint32_t)day);
    std::vector<EventPlan> out;
    auto add = [&](CityEventKind k) {
        const std::vector<int>& at = m_byKind[(int)k];
        if (at.empty()) return;
        const size_t first = (size_t)nykit::dice(rng, (int)at.size());
        for (size_t i = 0; i < at.size(); ++i) {
            const int site = at[(first + i) % at.size()];
            bool ok = true;
            for (const EventPlan& p : out) ok = ok && !clash(m_sites[(size_t)site], m_sites[(size_t)p.site]);
            if (!ok) continue;
            const EventInfo& info = cityEventInfo(k);
            EventPlan p;
            p.kind = k; p.day = day; p.site = site;
            p.number = day * 8 + (int)out.size();
            p.seed = mix(rng, 91);
            p.run = std::floor(nykit::pick(rng, info.first, info.last) * 4.0f + .5f) * .25f;
            p.build = p.run - info.hours[1];
            p.from = p.build - info.hours[0];
            p.clear = p.run + info.hours[2];
            p.over = p.clear + info.hours[3];
            out.push_back(p);
            return;
        }
    };
    // The great days. The snow comes on one of the last thirty of the year.
    const int snow = 335 + (int)(mix(m_seed, 4000u + (uint32_t)age) % 25u);
    if (year == 110 || year == 306) add(CityEventKind::Marathon);
    if (year == 75 || year == 169 || year == 327) add(CityEventKind::Parade);
    if (year == 184 || year == 364) add(CityEventKind::Fireworks);
    if (year == snow) add(CityEventKind::FirstSnow);

    const size_t want = std::max(out.size() + 1, (size_t)(2 + nykit::dice(rng, 3)));
    for (int tries = 0; tries < 12 && out.size() < want; ++tries) {
        float sum = 0, w[kCityEventKinds];
        for (int k = 0; k < kCityEventKinds; ++k) {
            w[k] = call((CityEventKind)k, week, year);
            for (const EventPlan& p : out) if (p.kind == (CityEventKind)k) w[k] = 0;
            sum += w[k];
        }
        float r = nykit::rnd(rng) * sum;
        for (int k = 0; k < kCityEventKinds; ++k) {
            if (w[k] <= 0) continue;
            r -= w[k];
            if (r <= 0) { add((CityEventKind)k); break; }
        }
    }
    return out;
}

} // namespace pm
