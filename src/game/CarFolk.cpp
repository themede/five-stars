// CarFolk.cpp - see the header.
#include "CarFolk.h"
#include "CityFleet.h"
#include "CurbCarsRoad.h"
#include "CurbCarsStock.h"
#include "Drivers.h"
#include "FolkBody.h"
#include "FolkSpeech.h"
#include "Traffic.h"
#include "DriversTraffic.h"
#include "../render/Renderer.h"
#include "../world/NyBus.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
constexpr double kEvery = .12;                           // seconds a pose is kept further off

float tall(tfolk::TfHat h) {
    using H = tfolk::TfHat;
    switch (h) {
    case H::None: case H::Muffs: case H::Hijab: return 0.0f;
    case H::Fedora: case H::Broad: case H::Sun: case H::Toque: case H::Turban: case H::Helmet: case H::Wrap: return .065f;
    case H::Peaked: case H::Bobble: case H::Bucket: case H::Kufi: return .040f;
    default: return .020f;
    }
}
tfolk::TfHat hatOf(const Townsfolk& t, int look) { return t.memberOf(look).wear[t.models()[(size_t)t.modelOf(look)].dress].hat; }
float eased(float since, float left) { return smoothstep01(since / .35f) * smoothstep01(left / .35f); }

} // namespace

// ================================ who is there ===============================
bool CarFolk::shows() const { return on && town && folkReal(town); }

void CarFolk::begin(double seconds, const FolkFrustum& view) {
    m_count = 0; m_seconds = seconds; m_view = view; ++m_frame;
    if (m_frame % 256 == 0) for (auto i = m_kept.begin(); i != m_kept.end();) i = m_frame - i->second.used > 300 ? m_kept.erase(i) : std::next(i);
}

bool CarFolk::sees(const Vec3& p, float rad) const {
    const Vec3 d = p - m_view.eye;
    const float z = dot(d, m_view.fwd), w = m_view.tanHalf * m_view.aspect;
    return z > -rad && std::fabs(dot(d, m_view.right)) < z * w + rad * std::sqrt(1.0f + w * w) && std::fabs(dot(d, m_view.up)) < z * m_view.tanHalf + rad * std::sqrt(1.0f + sq(m_view.tanHalf));
}

// No more than so many different ones: each has to be cooked, and nobody compares two cars.
int CarFolk::guest(uint32_t seed, int sex) {
    const uint32_t key = folk::mix(seed, 0x6E57u) % 72u * 3u + (uint32_t)(sex + 1);
    if (m_guests.size() > 200) m_guests.clear();
    const auto had = m_guests.find(key);
    if (had != m_guests.end()) return had->second;
    TownsfolkMoment in = moment;
    in.outdoors = false; in.rain = 0.0f; in.act = FolkAct::Stand;            // coats stay on, umbrellas and hoods do not
    int look = 0;
    for (uint32_t k = 0; k < 12; ++k) {
        look = town->grown(folk::mix(key + 1u, 0xCA0u + k), in, sex);
        if (!town->bagged(look) && tall(hatOf(*town, look)) < .03f) break;
    }
    return m_guests[key] = look;
}

int CarFolk::driverLook(int kind, uint32_t seed) {
    if (m_drivers.size() > 600) m_drivers.clear();
    const auto put = m_drivers.try_emplace((uint64_t)kind << 32 | seed, 0);
    if (!put.second) return put.first->second;
    DriverFigure f;
    f.seed = seed; f.kind = (DriverKind)kind;
    int look = town->named(driverPerson(f).member, seed);
    // With a rucksack on they drive only if both of the kind have one.
    if (town->bagged(look)) { f.seed ^= 128u; const int two = town->named(driverPerson(f).member, seed); if (!town->bagged(two)) look = two; }
    return put.first->second = look;
}

void CarFolk::show(const Kept& k, const Mat4& place, float away) {
    if (m_count >= m_shown.size()) m_shown.resize(m_count + 1);
    Shown& s = m_shown[m_count++];
    s.look = k.look; s.away = away;
    s.bones.resize((size_t)m_mesh.skel.skinCount());
    folkBones(k.pose, m_mesh, place, s.bones.data());
}

void CarFolk::sit(uint32_t key, int look, uint32_t seed, const CarSitter& s, const Mat4& place, float away, float further) {
    if (!sees(transformPoint(place, s.hip + Vec3(0, .35f, 0)), .75f)) return;
    Kept& k = m_kept[key];
    const bool other = k.look != look;
    k.used = m_frame;
    if (other || away < 12.0f || m_seconds - k.at > kEvery) {
        CarSitter t = s;
        t.hat = tall(hatOf(*town, look));
        if (other) {
            k.look = look;
            k.scale = clampf(town->stature(look, seed), .90f, 1.04f);
            for (int n = 0; n < 6 && pose(t, k.scale, m_seconds, k.pose) > .012f; ++n) k.scale -= .025f;      // who drives such a car fits it
        }
        pose(t, k.scale, m_seconds, k.pose);
        k.at = m_seconds - (other ? kEvery * folk::unit(key, 3) : 0.0);
    }
    show(k, place, away + further);
}

void CarFolk::traffic(const Traffic& t, const Drivers& all, const CurbCarStock& stock, float hour) {
    if (!shows()) return;
    const bool night = hour > 20.0f || hour < 5.0f;
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        const float away = lengthXZ(c.pos - m_view.eye);
        if (c.model < 0 || away >= kCars) continue;
        const CarRoom* room = stock.room((NyCarId)c.model, c.modelLook);
        if (!room || !sees(c.pos, c.halfLength + .5f)) continue;
        const Driver* d = all.driver(c.id);
        bool out = !d;                                             // nobody's
        for (const DriverFigure& f : all.figures()) out |= f.id == c.id;
        CurbRoadCar b;
        b.model = (NyCarId)c.model; b.look = c.modelLook;
        CurbRoadState st;
        st.pos = c.pos; st.yaw = c.yaw; st.pitch = c.pitch; st.damage = c.damage;
        const Mat4 place = curbRoadPose(b, st).world();
        const uint32_t own = folk::mix(c.id, 0x51A7u);
        for (const CarSeat& seat : room->seats) {
            const uint32_t seed = folk::mix(own, 40u + (uint32_t)seat.place);
            CarSitter s;
            s.hip = seat.hip; s.roof = seat.roof; s.floor = seat.floor; s.ahead = seat.ahead; s.rest = seat.rest; s.restLean = seat.restLean; s.seed = seed;
            if (seat.place == CarPlace::Driver) {
                if (out) continue;
                const int look = driverLook((int)d->kind, d->seed);
                s.drives = true; s.rim = room->rim; s.axis = room->axis; s.rimR = room->rimR; s.steer = c.steer;
                s.glance = c.intentTurn > -2 ? .6f * (float)c.intentTurn : 0.0f;
                const float now = eased(d->since, d->left);
                if (d->act == DriverAct::Thank || d->act == DriverAct::GiveWay) s.wave = now;
                else if (d->act == DriverAct::Protest) s.shake = now;
                else if (d->act == DriverAct::Hide) s.duck = now;
                for (const DriverSpeech& l : all.speech()) if (l.id == c.id) folkMouth(town, look, l.tone == DriverTone::Loud ? 1.0f : .7f);
                sit(c.id * 8u, look, d->seed, s, place, away, 1.5f);
                continue;
            }
            // Fares sit behind on the kerb side; a chauffeur has somebody there nearly always; a learner has the teacher.
            const DriverKind kind = d ? d->kind : DriverKind::Commuter;
            const bool fares = kind == DriverKind::Cabbie || kind == DriverKind::HailRide || kind == DriverKind::Chauffeur, works = kind == DriverKind::LateVan || kind == DriverKind::Tradesman;
            float share = seat.place == CarPlace::Beside ? .30f : seat.place == CarPlace::RearRight ? .12f : .07f;
            if (fares) share = seat.place == CarPlace::Beside ? .03f : seat.place == CarPlace::RearRight ? (night ? .75f : .58f) : .22f;
            else if (kind == DriverKind::Learner) share = seat.place == CarPlace::Beside ? 1.0f : 0.0f;
            else if (kind == DriverKind::Tourist || kind == DriverKind::Parent || kind == DriverKind::Sunday) share *= 1.9f;
            else if (works) share = seat.place == CarPlace::Beside ? .35f : 0.0f;
            if (folk::unit(seed, 1) >= share || (out && !d)) continue;
            sit(c.id * 8u + (uint32_t)seat.place, guest(seed, works ? 0 : -1), seed, s, place, away, 1.5f);
        }
    }
}

void CarFolk::buses(const CityFleet& f, float hour) {
    if (!shows()) return;
    static const std::vector<BusPlace> places = busPlaces();
    const auto& all = f.buses();
    m_aboard.resize(all.size());
    for (size_t i = 0; i < all.size() && i + 1 < f.poses().size(); ++i) {
        const FleetPose& p = f.poses()[i + 1];
        const float away = length(p.pos + Vec3(0, 1.5f, 0) - m_view.eye);
        // Who is aboard changes from stop to stop, but nobody is seen to come out of nothing.
        if (away >= kBuses || !sees(p.pos + Vec3(0, 1.5f, 0), 6.5f)) { m_aboard[i].leg = -1; continue; }
        if (m_aboard[i].leg < 0) m_aboard[i].leg = all[i].next;
        const Quat q = Quat::rotY(p.yaw) * Quat::rotX(-p.pitch);
        const Mat4 place = matFromQuatPos(q, p.pos);
        const float full = crush(hour);
        for (size_t n = 0; n < places.size(); ++n) {
            const BusPlace& at = places[n];
            // Everybody rides for some four stops, and they do not all get on together.
            const uint32_t seat = (uint32_t)(i * 64u + n), seed = folk::mix(folk::mix(seat, 0xB05u), (uint32_t)((m_aboard[i].leg + (int)(n % 4)) / 4));
            const Vec3 where = transformPoint(place, at.at);
            const float d = length(where + Vec3(0, .4f, 0) - m_view.eye);
            const uint32_t key = 0x80000000u + seat;
            if (at.what == BusPlace::Stands) {
                if (folk::unit(seed, 1) >= 1.4f * (full - .35f) || !sees(where + Vec3(0, .9f, 0), 1.0f)) continue;
                const int look = guest(seed);
                Kept& k = m_kept[key];
                k.used = m_frame;
                if (k.look != look || d < 12.0f || m_seconds - k.at > kEvery) {
                    k.look = look; k.at = m_seconds; k.scale = clampf(town->stature(look, seed), .96f, 1.04f);
                    FolkWho who; who.seed = seed; who.scale = k.scale;
                    FolkFit fit;
                    fit.sway = saturate(p.speed / 8.0f);
                    fit.hold = Vec3(.18f, nybus::kStrap - at.at.y, nybus::kStrapX - std::fabs(at.at.x));
                    folkPose(FolkAct::Strap, (float)std::fmod(m_seconds, 7200.0) + 10.0f * folk::unit(seed, 77), who, fit, k.pose);
                }
                show(k, matFromQuatPos(Quat::rotY(at.at.x > 0 ? HALF_PI : -HALF_PI), at.at) * place, d + 4.0f);
                continue;
            }
            CarSitter s;
            s.hip = at.at; s.floor = at.floor; s.seed = seed; s.lean = .13f;
            if (at.what == BusPlace::Driver) {
                s.seed = folk::mix(seat, 0xD21u); s.drives = true;
                s.rim = busRim(); s.axis = Vec3(0, 1, -.12f); s.rimR = nybus::kRimR; s.ahead = at.at.z + .60f; s.lean = .10f;
                sit(key, town->named(folk::mix(s.seed, 2u) % 3u ? "at the wheel of a bus" : "at the wheel of her bus", 0u), s.seed, s, place, d, 2.0f);
                continue;
            }
            if (folk::unit(seed, 1) >= full) continue;
            s.ahead = at.at.z + .40f;
            sit(key, guest(seed), seed, s, place, d, 4.0f);
        }
    }
}

void CarFolk::hired(const Mat4& body, const CarRoom& room, float steer) {
    if (!shows() || room.seats.empty()) return;
    const CarSeat& seat = room.seats[0];
    const float away = length(transformPoint(body, seat.hip + Vec3(0, .5f, 0)) - m_view.eye);
    if (away >= kCars) return;
    CarSitter s;
    s.hip = seat.hip; s.roof = seat.roof; s.floor = seat.floor; s.ahead = seat.ahead; s.rest = seat.rest; s.restLean = seat.restLean; s.seed = 0xCAB1Eu;
    s.drives = true; s.rim = room.rim; s.axis = room.axis; s.rimR = room.rimR; s.steer = steer;
    sit(0x7FFFFFFFu, driverLook((int)DriverKind::Cabbie, s.seed), s.seed, s, body, away, 1.0f);
}

void CarFolk::draw(Renderer& gfx, bool shadowPass) const {
    if ((shadowPass && !gfx.inDepthPrepass()) || gfx.pass() == RenderPass::Rays) return;
    for (size_t i = 0; i < m_count; ++i) {
        const Shown& s = m_shown[i];
        gfx.setBones(s.bones.data(), (int)s.bones.size());
        town->draw(gfx, s.look, s.away, shadowPass);
    }
}

} // namespace pm
