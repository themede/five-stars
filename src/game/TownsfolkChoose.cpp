// Who comes, and in what: by the quarter, the hour, the thermometer and the rain.
#include "Townsfolk.h"
#include <cstring>
#include "../world/NewYork.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

namespace pm {

namespace {
uint32_t stir(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return h;
}
float part(uint32_t a, uint32_t b) { return ((float)(stir(a, b) >> 8) + 0.5f) / 16777216.0f; }

// 1 while they are about, down to nothing an hour outside of it; the day goes round.
float hoursOf(const Townsfolk::Member& m, float hour) {
    if (m.to - m.from >= 24.0f) return 1.0f;
    float best = 0.0f;
    for (float h : { hour, hour + 24.0f, hour - 24.0f }) best = std::max(best, saturate(std::min(h - m.from, m.to - h) + 1.0f));
    return best;
}
} // namespace

// ---- cutting it all ---------------------------------------------------------------------------
void Townsfolk::build(const HumanRig& rig) {
    m_cast = cast();
    m_models.clear();
    for (size_t i = 0; i < m_cast.size(); ++i)
        for (int d = 0; d < kDresses; ++d) {
            if (!m_cast[i].has[d]) continue;
            m_cast[i].model[d] = (int)m_models.size();
            Model m;
            m.member = (int)i; m.dress = d; m.bagged = m_cast[i].wear[d].bag != tfolk::TfBag::None;
            m_models.push_back(std::move(m));
        }
    // Each is on its own, so as many at once as there are hands, and one core left for the rest.
    std::atomic<size_t> next{ 0 };
    auto work = [&] {
        for (size_t k; (k = next.fetch_add(1)) < m_models.size();) {
            Model& m = m_models[k];
            const Member& who = m_cast[(size_t)m.member];
            for (int d = 0; d < 3; ++d) tfolk::townBuild(rig, who.who, who.wear[m.dress], d, m.mesh[d]);
        }
    };
    const unsigned hands = std::min(8u, std::max(2u, std::thread::hardware_concurrency()) - 1u);
    std::vector<std::thread> crew;
    for (unsigned i = 1; i < hands; ++i) crew.emplace_back(work);
    work();
    for (std::thread& t : crew) t.join();
}

// ---- where they are ------------------------------------------------------------------------------
TownsfolkPlace Townsfolk::placeOf(FolkHall hall, FolkJob job, FolkAct act, NyZone zone) {
    using P = TownsfolkPlace;
    if (act == FolkAct::Barber) return P::Barber;
    if (act == FolkAct::Cook) return P::Kitchen;
    if (act == FolkAct::Sweep) return P::Cleaning;
    if (act == FolkAct::Tray) return P::Tables;
    if (job == FolkJob::Busk) return P::Music;
    if (job == FolkJob::Work) {
        if (hall == FolkHall::Office || hall == FolkHall::Court || hall == FolkHall::Library || hall == FolkHall::Lobby || hall == FolkHall::Museum) return P::Desk;
        if (act == FolkAct::Wipe && (hall == FolkHall::Eatery || hall == FolkHall::Bar)) return P::Tables;
        return P::Counter;
    }
    switch (hall) {
    case FolkHall::Subway: case FolkHall::Tickets: case FolkHall::Elevated: case FolkHall::Terminal: return P::Station;
    case FolkHall::Lobby: case FolkHall::Court: return P::Downtown;
    case FolkHall::Office: return P::Desk;
    case FolkHall::Library: case FolkHall::Museum: return P::Culture;
    case FolkHall::Church: return P::Worship;
    case FolkHall::Market: return P::Market;
    case FolkHall::Bar: case FolkHall::Lounge: return P::Night;
    case FolkHall::Gym: return P::Gym;
    case FolkHall::Park: return P::Park;
    case FolkHall::Eatery: case FolkHall::Shop: return P::Shops;
    default: break;
    }
    switch (zone) {
    case NyZone::Tower: case NyZone::Landmark: return P::Downtown;
    case NyZone::Loft: case NyZone::Warehouse: return P::Lofts;
    case NyZone::Brownstone: case NyZone::Frame: case NyZone::Flats: case NyZone::Tenement: return P::Homes;
    case NyZone::Park: case NyZone::Shore: case NyZone::Fair: return P::Park;
    case NyZone::Quay: return P::Market;
    default: return P::Shops;
    }
}

bool Townsfolk::fits(FolkAct a, bool child) {
    if (!child) return true;
    switch (a) {
    case FolkAct::Stand: case FolkAct::Pockets: case FolkAct::OnHips: case FolkAct::Phone: case FolkAct::Wait: case FolkAct::Gaze: case FolkAct::Photo: case FolkAct::Talk: case FolkAct::Clap: case FolkAct::ArmsFolded:
    case FolkAct::Sit: case FolkAct::SitPhone: case FolkAct::SitBook: case FolkAct::SitTalk: case FolkAct::SitSteps: case FolkAct::Dance: case FolkAct::Dribble: case FolkAct::Stretch: case FolkAct::Pole: return true;
    default: return false;
    }
}

// Every member draws a lot of their own out of the seed, and the best one comes. When the
// hour or the quarter changes a weight a little, nearly everybody stays who they were.
int Townsfolk::lookFor(uint32_t seed, const TownsfolkMoment& m) const {
    if (m_models.empty()) return 0;
    const uint32_t here = 1u << (int)m.place;
    int best = 0;
    float top = -1.0f;
    for (size_t i = 0; i < m_cast.size(); ++i) {
        const Member& c = m_cast[i];
        if (c.share <= 0.0f) continue;                         // who is only sent for by name
        if (c.who.fig.child && !fits(m.act, true)) continue;
        if (m.sex >= 0 && (c.who.fig.female > 0.5f) != (m.sex == 1)) continue;
        float w = c.share * hoursOf(c, m.hour) * (c.places & here ? 1.0f : 0.0f);
        // A few of everybody are everywhere, but nobody is at work by mistake.
        if (w <= 0.0f && m.place < TownsfolkPlace::Desk && !(c.places & ~((1u << (int)TownsfolkPlace::Desk) - 1u) & ~(1u << (int)TownsfolkPlace::Desk))) w = (m.place == TownsfolkPlace::Works ? 0.012f : 0.055f) * c.share * hoursOf(c, m.hour);
        if (w <= 0.0f) w = 1e-5f;                              // somebody has to come
        const float lot = std::pow(part(seed, 100u + (uint32_t)i), 1.0f / w);
        const float key = w <= 1e-5f ? -1.0f + 0.5f * part(seed, 100u + (uint32_t)i) : lot;
        if (key > top) { top = key; best = (int)i; }
    }
    const Member& c = m_cast[(size_t)best];
    // Some feel the cold and some do not; children are wrapped up, runners are not.
    float feels = m.degrees + 5.0f * (part(seed, 7) - 0.5f) - (c.who.fig.child ? 1.5f : 0.0f) - (c.who.fig.age > 65.0f ? 2.5f : 0.0f);
    const bool stays = m.place == TownsfolkPlace::Desk || m.place == TownsfolkPlace::Gym || m.place >= TownsfolkPlace::Kitchen;
    if (m.outdoors) feels -= 2.0f * saturate(m.rain * 1.5f) + (m.hour < 6.5f || m.hour > 21.0f ? 2.0f : 0.0f);
    else feels = stays ? 20.0f + 3.0f * part(seed, 8) : lerpf(feels, 19.0f, 0.35f);          // who only comes in keeps the coat on
    int d = m.outdoors && m.rain > 0.22f && c.has[Wet] && part(seed, 9) < 0.75f ? Wet : feels > 20.5f ? Warm : feels > 9.0f ? Mild : Cold;
    if (!c.has[d]) {
        // The nearest thing in the cupboard.
        static const int kNext[kDresses][4] = { { Warm, Mild, Cold, Wet }, { Mild, Warm, Cold, Wet }, { Cold, Mild, Warm, Wet }, { Wet, Cold, Mild, Warm } };
        for (int k : kNext[d]) if (c.has[k]) { d = k; break; }
    }
    const int colours = (int)c.dyes[d].size();
    return (int)(stir(seed, 21) % (uint32_t)kFaces) << 16 | (c.model[d] * kTints + (int)(stir(seed, 11) % (uint32_t)std::max(colours, 1)));
}

int Townsfolk::named(const char* member, uint32_t seed) const {
    for (const Member& c : m_cast)
        if (!std::strcmp(c.name, member))
            for (int d : { (int)Mild, (int)Warm, (int)Cold, (int)Wet })
                if (c.has[d]) return (int)(stir(seed, 21) % (uint32_t)kFaces) << 16 | (c.model[d] * kTints + (int)(seed % (uint32_t)std::max((int)c.dyes[d].size(), 1)));
    return 0;
}

int Townsfolk::grown(uint32_t seed, const TownsfolkMoment& m, int sex) const {
    if (m_grown.size() > 600) m_grown.clear();                 // the weather has turned by then
    const auto had = m_grown.find(seed);
    if (had != m_grown.end()) return had->second;
    TownsfolkMoment n = m;
    if (sex >= 0) n.sex = sex;
    int look = lookFor(seed, n);
    for (uint32_t k = 1; k < 12 && child(look); ++k) look = lookFor(stir(seed, 900u + k), n);
    return m_grown[seed] = look;
}

TownsfolkGuest Townsfolk::arrive(uint32_t seed, const TownsfolkMoment& m, FolkCarry carry) const {
    TownsfolkGuest g;
    g.act = m.act; g.carry = carry;
    if (m_models.empty()) return g;
    g.look = lookFor(seed, m);
    g.scale = stature(g.look, seed);
    g.woman = memberOf(g.look).who.fig.female > 0.5f;
    g.child = child(g.look);
    // The rail over the seats is out of reach below this: they hold on to their bags.
    if (g.act == FolkAct::Strap && g.scale < 0.955f) g.act = FolkAct::Bags;
    if (g.child) { if (carry != FolkCarry::Umbrella && carry != FolkCarry::Phone) g.carry = FolkCarry::Free; }
    else if (bagged(g.look) && (carry == FolkCarry::Bag || carry == FolkCarry::Case)) g.carry = FolkCarry::Free;
    // Nobody in a raincoat with its hood up holds an umbrella as well.
    if (g.carry == FolkCarry::Umbrella && memberOf(g.look).wear[m_models[(size_t)modelOf(g.look)].dress].hat == tfolk::TfHat::Hood) g.carry = FolkCarry::Free;
    return g;
}

NyZone Townsfolk::zoneAt(const NewYork& city, const Vec3& p) {
    float best = 1e30f;
    NyZone z = NyZone::Shops;
    for (const std::vector<NyBlock>* side : { &city.blocks(), &city.kings() }) for (const NyBlock& b : *side) {
        const float dx = std::max(std::max(b.x0 - p.x, p.x - b.x1), 0.0f), dz = std::max(std::max(b.z0 - p.z, p.z - b.z1), 0.0f), d = dx * dx + dz * dz;
        if (d < best) { best = d; z = b.zone; }
    }
    return z;
}

int Townsfolk::looksOf(int model) const { const Model& m = m_models[(size_t)model]; return std::max(1, (int)m_cast[(size_t)m.member].dyes[m.dress].size()); }

Vec3 Townsfolk::tintOf(int look) const {
    if (m_models.empty()) return Vec3(1, 1, 1);
    const Model& m = m_models[(size_t)modelOf(look)];
    const std::vector<Vec3>& d = m_cast[(size_t)m.member].dyes[m.dress];
    return d.empty() ? Vec3(1, 1, 1) : d[(size_t)((std::max(look, 0) & 0xFFFF) % kTints) % d.size()];
}

float Townsfolk::stature(int look, uint32_t seed) const {
    if (m_models.empty()) return 1.0f;
    const tfolk::TfFigure& f = memberOf(look).who.fig;
    // Two of the same mould are not of the same height.
    return clampf(f.height * (1.0f + (f.child ? 0.035f : 0.022f) * (part(seed, 12) + part(seed, 13) - 1.0f)), 0.55f, 1.12f);
}

} // namespace pm
