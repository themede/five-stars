// =============================================================================
//  city_sound_town.cpp - who is heard, from where, and at what hour.
//
//  The director over the real layout of New York: walks, drives, teleports, days and
//  nights, with trains, boats and traffic made up here. Then its orders go through
//  the mixer into memory, and the sound itself is asked: does a siren drop when it has
//  passed, does anything click, what does it cost.
//
//  Build: build_ny\t.bat city_sound_town.cpp and the sources of city_sound.cpp, with
//    src\audio\CitySound.cpp src\audio\CityVoicesPlaces.cpp src\world\NyDetail.cpp
//    src\world\NewYork.cpp src\world\StandTops.cpp src\world\Highway.cpp src\world\Roads.cpp
//    src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp
//    src\world\NyElevated.cpp src\world\NyElevatedTrain.cpp src\world\NyElevatedStation.cpp
//  `city_sound_town.exe wav` also writes walks to listen to into build_ny\snd.
// =============================================================================
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "../src/audio/CitySound.h"
#include "../src/world/NewYork.h"
#include "../src/world/NyElevated.h"
#include "../src/world/NyPark.h"
#include "../src/world/Roads.h"
using namespace pm;

namespace {

int failed = 0;
void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-62s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    failed += !ok;
}

struct Room3 { Vec3 lo, hi; float ambient, muffle; char name[32]; };      // shaped like NyRoom

// Traffic, trains, a ferry and people round a listener; as main.cpp would feed them.
struct Town {
    std::vector<CityCar>   cars;
    std::vector<CityTrain> trains;
    std::vector<CityBoat>  boats;
    std::vector<CitySiren> sirens;
    std::vector<Vec3>      people;
    double t = 0.0;
    int    carCount = 70;

    void step(double dt, const Vec3& ear) {
        t += dt;
        cars.clear(); trains.clear(); boats.clear(); people.clear();
        for (int i = 0; i < carCount; ++i) {
            CityCar c;
            const float x = ny::kAvenueX[i % ny::kAvenues] + (i & 8 ? 3.5f : -3.5f), way = i & 8 ? 1.0f : -1.0f;
            // They go for twelve seconds and stand for eight.
            const double beat = t + i * 3.7, in = std::fmod(beat, 20.0);
            const float v = (float)(in < 3 ? 4 * in : in < 9 ? 12 : in < 12 ? 4 * (12 - in) : 0);
            const double gone = std::floor(beat / 20.0) * 108.0 + (in < 3 ? 2 * in * in : in < 9 ? 18 + 12 * (in - 3) : in < 12 ? 108 - 2 * (12 - in) * (12 - in) : 108);
            const double z = std::fmod(gone * way + i * 137.0 + 1.0e6, 1900.0) - 950.0;
            c.id = i; c.pos = Vec3(x, 0.6f, (float)z); c.vel = Vec3(0, 0, way * v);
            c.engine = (CityEngine)(i % 17 == 0 ? 5 : i % 11 == 0 ? 4 : i % 4);
            c.effort = in < 3 ? 0.8f : in < 9 ? 0.25f : 0.0f;
            c.honking = i % 9 == 0 && in > 14.0 && in < 14.6;
            c.doors = c.engine == CityEngine::Bus && in > 13.0 && in < 18.0;
            cars.push_back(c);
        }
        for (int k = 0; k < nyel::kTrains; ++k) {
            const nyel::Car a = nyel::car(t, k, 0), b = nyel::car(t, k, nyel::kCars - 1);
            CityTrain tr;
            tr.id = k; tr.a = a.pos; tr.b = b.pos; tr.dir = a.dir; tr.speed = a.speed; tr.door = a.door;
            tr.curve = 0;
            for (int i = 0; i < nyel::kCars; ++i) {                     // a car between the two tracks is on a crossover
                const float off = std::fabs(std::fabs(nyel::car(t, k, i).pos.x - nyel::kX) - nyel::kTrack);
                if (off > 0.05f) tr.curve = 0.8f;
            }
            trains.push_back(tr);
        }
        const double leg = std::fmod(t, 120.0);
        boats.push_back({ 1, Vec3(847.0f + (leg < 40 ? 0.0f : 7.0f * (float)(leg - 40)), -0.35f, 14.0f), CityBoatKind::Ferry });
        boats.push_back({ 2, Vec3(1000.0f, -0.35f, (float)std::fmod(t * 3.2, 900.0) - 450.0f), CityBoatKind::Tug });
        boats.push_back({ 3, Vec3(1005.0f, -0.35f, -60.0f), CityBoatKind::Buoy });
        for (int i = 0; i < 14; ++i) people.push_back(Vec3(ear.x + 5.0f * std::sin(i * 2.4f), 0, ear.z + (float)(i - 7) * 4.0f));
    }
    CityFeed feed(const Vec3& ear, float hour) const {
        CityFeed f;
        f.ear = ear; f.hour = hour; f.seconds = t;
        f.cars = cars.data(); f.carCount = (int)cars.size();
        f.trains = trains.data(); f.trainCount = (int)trains.size();
        f.boats = boats.data(); f.boatCount = (int)boats.size();
        f.sirens = sirens.data(); f.sirenCount = (int)sirens.size();
        f.people = people.data(); f.peopleCount = (int)people.size();
        return f;
    }
};

constexpr float kFrame = 1.0f / 60.0f;
constexpr int   kPerFrame = kCityRate / 60;

int sounding(const CityOrders& o) { int n = 0; for (const CityOrder& s : o.slot) n += s.serial != 0; return n; }
bool plays(const CityOrders& o, CityVoiceKind k) { for (const CityOrder& s : o.slot) if (s.serial && s.kind == k && s.gain > 0.002f) return true; return false; }
float loudOf(const CityOrders& o, CityVoiceKind k) { float g = 0; for (const CityOrder& s : o.slot) if (s.serial && s.kind == k) g = std::max(g, s.gain); return g; }
// All of it at the ear, as the director weighs it.
float loudness(const CityOrders& o) {
    float e = 0;
    for (const CityOrder& s : o.slot) if (s.serial) e += sq(s.gain * cityVoiceInfo(s.kind).typical * 8.0f * (0.3f + 0.7f * s.drive.effort));
    return std::sqrt(e);
}
float hold(CitySound& c, Town& w, const Vec3& ear, float hour, float seconds, std::set<CityVoiceKind>* heard = nullptr) {
    float sum = 0;
    const int n = (int)(seconds * 60);
    for (int i = 0; i < n; ++i) {
        w.step(kFrame, ear);
        c.update(w.feed(ear, hour), kFrame);
        sum += loudness(c.orders()) / (float)n;
        if (heard) for (const CityOrder& s : c.orders().slot) if (s.serial && s.gain > 0.004f) heard->insert(s.kind);
    }
    return sum;
}

void writeWav(const char* name, const std::vector<short>& s) {
    char path[128];
    std::snprintf(path, sizeof(path), "build_ny/snd/%s.wav", name);
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb") || !f) return;
    const uint32_t bytes = (uint32_t)(s.size() * 2), h[] = { 36 + bytes }, g[] = { 16, 1u | (2u << 16), (uint32_t)kCityRate, (uint32_t)kCityRate * 4, 4u | (16u << 16) };
    std::fwrite("RIFF", 1, 4, f); std::fwrite(h, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(g, 4, 5, f);
    std::fwrite("data", 1, 4, f); std::fwrite(&bytes, 4, 1, f); std::fwrite(s.data(), 2, s.size(), f);
    std::fclose(f);
}

const Vec3 kSpawn(-69.5f, 1.7f, -148.0f);

void director(const NewYork& city) {
    std::printf("the director\n");
    auto c = std::make_unique<CitySound>();
    c->init(city);
    std::map<std::string, int> kinds;
    for (const CityPlace& p : c->places()) ++kinds[cityVoiceInfo(p.kind).name];
    std::printf("       %zu places:", c->places().size());
    for (const auto& k : kinds) std::printf(" %s %d,", k.first.c_str(), k.second);
    std::printf("\n");

    // Ten minutes of walking, driving and being put elsewhere.
    Town w;
    w.carCount = 260;                                    // more than there are seats for
    Vec3 ear = kSpawn;
    uint32_t rng = 9;
    auto unit = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    int most = 0, most2 = 0, twice = 0, wrong = 0, reused = 0, jumps = 0, cuts = 0;
    float worst = 0;
    CityOrders was;
    Vec3 go(0, 0, 1.6f);
    bool put = false;
    for (int i = 0; i < 60 * 600; ++i) {
        if (i % 600 == 0) { const float v = i % 1800 ? 1.6f : 16.0f; go = unit() < 0.5f ? Vec3(unit() < 0.5f ? v : -v, 0, 0) : Vec3(0, 0, unit() < 0.5f ? v : -v); }
        put = i % 3600 == 3599;
        if (put) ear = Vec3(lerpf(-600, 800, unit()), 1.7f, lerpf(-900, 900, unit()));
        else ear += go * kFrame;
        w.step(kFrame, ear);
        CityFeed f = w.feed(ear, std::fmod(8.0f + (float)i / 3600.0f, 24.0f));
        f.vel = go;
        c->update(f, kFrame);
        const CityOrders& o = c->orders();
        most = std::max(most, sounding(o)); most2 = std::max(most2, c->stats().playing);
        std::set<uint32_t> ids;
        for (int k = 0; k < kCitySlots; ++k) {
            const CityOrder &a = was.slot[k], &b = o.slot[k];
            if (b.serial) twice += !ids.insert(b.serial).second;
            wrong += !std::isfinite(b.gain) || b.gain < 0 || b.gain > 1.01f || std::fabs(b.pan) > 1 || b.cut < 20 || b.drive.pitch < 0.7f || b.drive.pitch > 1.4f;
            // A seat goes from one voice to the next only when the first is silent.
            const bool oneShot = a.serial && cityVoiceLife(a.kind, a.variant, a.seed) > 0;
            if (a.serial && b.serial != a.serial && !oneShot) { cuts += a.gain > 0.10f; worst = std::max(worst, a.gain); }
            reused += a.serial && b.serial && a.serial != b.serial;
            if (!put && a.serial && a.serial == b.serial) jumps += std::fabs(b.gain - a.gain) > 0.15f;
        }
        was = o;
    }
    check(most <= kCitySlots, "most voices at once, fading ones too", most);
    check(most2 <= CitySound::kPlay && most2 <= CitySound::kPlay && most2 >= 14, "most that play", most2);
    check(twice == 0, "a voice in two seats", twice);
    check(wrong == 0, "orders out of range", wrong);
    check(cuts == 0, "loudest gain at which a voice was let go", worst);
    check(jumps == 0, "gains that jump by 0.15 in a frame", jumps);
    check(c->stats().stolen > 20, "voices that lost their place on the way", c->stats().stolen);

    // A fair: sixty things of every kind within forty metres, and somebody running
    // through it. More than the seats; what is given up is given up slowly.
    {
        auto fair = std::make_unique<CitySound>();
        fair->initEmpty(4);
        for (int i = 0; i < 90; ++i) {
            CityPlace p;
            p.kind = (CityVoiceKind)(i % kCityVoiceKinds);
            if (cityVoiceLife(p.kind, 0, 1) > 0) continue;
            p.seed = (uint32_t)i + 1; p.a = p.b = Vec3(40 * std::sin(i * 2.4f), 1.5f, 40 * std::cos(i * 1.7f));
            fair->addPlace(p);
        }
        CityFeed f; f.hour = 12; f.wind = 12;
        int full = 0, over = 0;
        float last = 0, leap = 0, usual = 0;
        const int n = 60 * 20;
        for (int i = 0; i < n; ++i) {
            f.ear = Vec3(30 * std::sin(i * 0.004f), 1.7f, 30 * std::sin(i * 0.0063f));
            fair->update(f, kFrame);
            full += fair->stats().playing == CitySound::kPlay;
            over += sounding(fair->orders()) > kCitySlots || fair->stats().playing > CitySound::kPlay;
            float pcm[2 * kPerFrame] = {};
            fair->mix(pcm, kPerFrame);
            for (int k = 0; k < kPerFrame; ++k) { leap = std::max(leap, std::fabs(pcm[2 * k] - last)); usual += sq(pcm[2 * k] - last) / (float)(n * kPerFrame); last = pcm[2 * k]; }
        }
        check(over == 0 && full > n * 9 / 10, "a fair: frames with all twenty playing, of all", (double)full / n);
        check(fair->stats().stolen > 10, "places taken there", fair->stats().stolen);
        check(leap < 14 * std::sqrt(usual), "largest step in its sound over the usual one", leap / std::sqrt(usual));
    }

    // The same feeds, the same orders.
    auto a = std::make_unique<CitySound>(), b = std::make_unique<CitySound>();
    a->init(city, 5); b->init(city, 5);
    Town wa, wb;
    int differ = 0;
    for (int i = 0; i < 3000; ++i) {
        wa.step(kFrame, kSpawn); wb.step(kFrame, kSpawn);
        a->update(wa.feed(kSpawn, 9), kFrame); b->update(wb.feed(kSpawn, 9), kFrame);
        for (int k = 0; k < kCitySlots; ++k) differ += a->orders().slot[k].serial != b->orders().slot[k].serial || a->orders().slot[k].gain != b->orders().slot[k].gain || a->orders().slot[k].kind != b->orders().slot[k].kind;
    }
    check(differ == 0, "orders that differ between two runs", differ);

    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 600; ++i) a->update(wa.feed(kSpawn, 9), kFrame);
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 600.0;
    check(us < 400.0, "one frame of it, microseconds", us);
}

void places(const NewYork& city) {
    std::printf("where\n");
    using K = CityVoiceKind;
    struct Spot { const char* name; Vec3 at; std::vector<K> hears; };
    const Spot spots[] = {
        { "the start",      kSpawn, { K::Vehicle, K::TrafficWash, K::Murmur, K::Buckets } },
        { "under the el",   Vec3(437, 1.7f, -400), { K::TrainRoll, K::TrainViaduct, K::DoorChime, K::Vehicle } },
        { "the crossover",  Vec3(437, 1.7f, -798), { K::TrainSqueal, K::TrainBrake, K::TrainMotor } },
        { "the park",       nypark::kCarousel + Vec3(14, 1.7f, 4), { K::Organ, K::Murmur, K::Playground } },
        { "the river",      Vec3(758, 1.7f, 20), { K::Lapping, K::Gulls, K::ShipHorn, K::ShipEngine, K::Sax } },
        { "the market",     city.site(NySite::Market).centre() + Vec3(0, 1.7f, 0), { K::MarketCall, K::Murmur, K::Clatter } },
        { "the crane",      Vec3(-565, 1.7f, 190), { K::Hammer, K::Drill, K::Compressor, K::ReverseBeep } },
        { "the ball court", Vec3(-150, 1.7f, 200), { K::Basketball } } };
    for (const Spot& s : spots) {
        auto c = std::make_unique<CitySound>();
        c->init(city, 21);
        Town w;
        std::set<K> heard;
        hold(*c, w, s.at, 15.0f, 160, &heard);
        std::string missing;
        for (K k : s.hears) if (!heard.count(k)) missing += std::string(" ") + cityVoiceInfo(k).name;
        std::printf("  %s  %-15s %2zu kinds in 160 s%s%s\n", missing.empty() ? "ok  " : "FAIL", s.name, heard.size(), missing.empty() ? "" : ", but not:", missing.c_str());
        failed += !missing.empty();
    }
}

void hours(const NewYork& city) {
    std::printf("the day\n");
    float at[24], dayMost = 0, dayLeast = 9;
    int busiest = 0, quietest = 0;
    for (int h = 0; h < 24; h += 1) {
        auto c = std::make_unique<CitySound>();
        c->init(city, 3);
        Town w;
        w.carCount = (int)(90.0f * cityDay((float)h).traffic);             // the game thins its traffic, or should
        w.t = 100;
        at[h] = hold(*c, w, Vec3(-335, 1.7f, -290), (float)h + 0.5f, 14);
        if (at[h] > dayMost) { dayMost = at[h]; busiest = h; }
        if (at[h] < dayLeast) { dayLeast = at[h]; quietest = h; }
    }
    std::printf("       ");
    for (int h = 0; h < 24; ++h) std::printf("%d:%.2f ", h, at[h]);
    std::printf("\n");
    check(quietest >= 2 && quietest <= 5, "the quietest hour", quietest);
    check(busiest >= 7 && busiest <= 19, "the busiest", busiest);
    check(dayMost > 1.8f * dayLeast, "how much louder", dayMost / dayLeast);
    check(cityDay(8).traffic > cityDay(11).traffic && cityDay(17).traffic > cityDay(14).traffic && cityDay(4).traffic < 0.1f, "two rush hours, and four in the morning", cityDay(4).traffic);
    float bend = 0;
    for (float h = 0; h < 24; h += 0.01f) bend = std::max(bend, std::fabs(cityDay(h + 0.01f).traffic - cityDay(h).traffic));
    check(bend < 0.01f, "the curve has no step, midnight included", bend);

    // The clock strikes the hour, and only when time passes, not when it is set.
    auto strokes = [&](float from, float by, float set) {
        auto c = std::make_unique<CitySound>();
        c->init(city, 3);
        CityFeed f;
        f.ear = city.site(NySite::Cathedral).centre() + Vec3(-140, 1.7f, 0);
        f.hour = from;
        c->update(f, kFrame);
        if (set >= 0) f.hour = set;
        int n = 0;
        for (int i = 0; i < 200; ++i) {
            f.hour = std::fmod(f.hour + by, 24.0f);
            c->update(f, kFrame);
            for (const CityOrder& s : c->orders().slot) if (s.serial && s.kind == CityVoiceKind::HourBell) n = std::max(n, s.variant);
        }
        return n;
    };
    check(strokes(14.99f, 0.0002f, -1) == 3, "strokes at three in the afternoon", strokes(14.99f, 0.0002f, -1));
    check(strokes(23.99f, 0.0002f, -1) == 12, "strokes at midnight", strokes(23.99f, 0.0002f, -1));
    check(strokes(9.5f, 0.0f, 16.2f) == 0, "strokes when the clock is set by hand", strokes(9.5f, 0.0f, 16.2f));
}

void walls(const NewYork& city) {
    std::printf("walls, rooms, distance\n");
    using K = CityVoiceKind;
    // A siren 170 m off: down the same avenue, and behind the block.
    auto siren = [&](const Vec3& ear, const Vec3& at, float& cut, const std::vector<Room3>* rooms, float cabin = 0) {
        auto c = std::make_unique<CitySound>();
        c->init(city, 3);
        if (rooms) c->setRooms(*rooms);
        CitySiren s; s.id = 4; s.pos = at;
        CityFeed f; f.ear = ear; f.hour = 4; f.sirens = &s; f.sirenCount = 1; f.cabin = cabin;
        for (int i = 0; i < 120; ++i) c->update(f, kFrame);
        for (const CityOrder& o : c->orders().slot) if (o.serial && o.kind == K::Siren) { cut = o.cut; return o.gain; }
        cut = 0;
        return 0.0f;
    };
    float open, shut, inside, cab, far1;
    const Vec3 ear(-60, 1.7f, -280);
    const float a = siren(ear, Vec3(-60, 1.5f, -450), open, nullptr), b = siren(ear, Vec3(-200, 1.5f, -184), shut, nullptr);
    check(b < 0.6f * a && b > 0.05f * a, "behind a block of houses, of what the avenue brings", b / a);
    check(shut < 0.25f * open, "and its top, Hz", shut);
    const float d = siren(ear, Vec3(-60, 1.5f, -780), far1, nullptr);
    check(d < 0.5f * a && far1 < open, "500 m against 170 m", d / a);
    std::vector<Room3> rooms = { { ear - Vec3(8, 1.7f, 10), ear + Vec3(8, 3, 10), 0.3f, 0.7f, "" } };
    const float r = siren(ear, Vec3(-60, 1.5f, -450), inside, &rooms);
    check(r < 0.45f * a && inside < 0.2f * open, "from inside a shop", r / a);
    const float q = siren(ear, Vec3(-60, 1.5f, -450), cab, nullptr, 1.0f);
    check(q < 0.6f * a && cab < 0.3f * open, "from inside a car", q / a);

    // A train under the street: a mutter through the pavement, a roar on the platform.
    auto below = [&](float y, float& cut) {
        auto c = std::make_unique<CitySound>();
        c->init(city, 3);
        std::vector<Room3> platform = { { Vec3(-71, -8.1f, -225), Vec3(-49, -4, -95), .2f, .85f, "" } };
        c->setRooms(platform);
        CityTrain t; t.id = 3; t.under = true; t.a = Vec3(-62, -9, -300); t.b = Vec3(-62, -9, -190); t.dir = Vec3(0, 0, 1); t.speed = 11;
        CityFeed f; f.ear = Vec3(-69, y, -170); f.hour = 4; f.trains = &t; f.trainCount = 1;
        for (int i = 0; i < 90; ++i) c->update(f, kFrame);
        for (const CityOrder& o : c->orders().slot) if (o.serial && o.kind == K::TrainRoll) { cut = o.cut; return o.gain; }
        cut = 0;
        return 0.0f;
    };
    float roar, mutter;
    const float deep = below(-6.2f, roar), street = below(1.7f, mutter);
    check(street > 0.02f && street < 0.25f * deep, "the subway from the pavement, against from its platform", street / deep);
    check(mutter < 500 && roar > 8000, "and what is left of its top, Hz", mutter);

    // In the room with it, nothing is lost, and the room answers by its size.
    auto c = std::make_unique<CitySound>();
    c->initEmpty(3);
    std::vector<Room3> two = { { Vec3(-3, -.1f, -4), Vec3(3, 3.2f, 4), .3f, .6f, "" }, { Vec3(100, -.1f, -20), Vec3(150, 24, 20), .3f, .5f, "" } };
    CityPlace p; p.kind = K::Clatter; p.a = p.b = Vec3(1, 1, 2); c->addPlace(p); p.a = p.b = Vec3(120, 1, 2); c->addPlace(p); p.a = p.b = Vec3(6, 1, 2); p.kind = K::Vent; c->addPlace(p);
    c->setRooms(two);
    CityFeed f; f.ear = Vec3(0, 1.7f, 0); f.hour = 12;
    for (int i = 0; i < 60; ++i) c->update(f, kFrame);
    const float shop = c->orders().room.size, near1 = loudOf(c->orders(), K::Clatter), vent = loudOf(c->orders(), K::Vent);
    check(near1 > 0.15f && vent < 0.05f, "a shop's own sounds, and the vent outside it", vent / near1);
    f.ear = Vec3(125, 1.7f, 0);
    for (int i = 0; i < 60; ++i) c->update(f, kFrame);
    check(c->orders().room.size > 3 * shop && c->orders().room.ring > 1.5f, "the hall is larger than the shop, times", c->orders().room.size / shop);
    check(plays(c->orders(), K::RoomTone), "a room has air", 1);
}

// ---- and as sound ----------------------------------------------------------------
float crossings(const std::vector<float>& s, size_t from, size_t to) {
    int n = 0;
    for (size_t i = from + 1; i < to; ++i) n += s[i - 1] < 0 && s[i] >= 0;
    return (float)n * (float)kCityRate / (float)(to - from);
}

void sound(const NewYork& city, bool wav) {
    std::printf("as it sounds\n");
    // A siren held on one note, by at 30 m/s. Its pitch, coming and going.
    {
        auto c = std::make_unique<CitySound>();
        c->initEmpty(3);
        c->volume = 1.0f;
        CityFeed f; f.ear = Vec3(0, 1.7f, 0); f.hour = 3.5f;
        CitySiren s; s.id = 1; s.mode = 2; s.vel = Vec3(0, 0, 30);
        f.sirens = &s; f.sirenCount = 1;
        std::vector<float> pcm;
        float before = 0, after = 0, nearest = 0;
        int nb = 0, na = 0;
        for (int i = 0; i < 60 * 12; ++i) {
            const float t = (float)i * kFrame;
            s.pos = Vec3(10, 1.5f, -180 + 30 * t);
            c->update(f, kFrame);
            float block[2 * kPerFrame] = {};
            c->mix(block, kPerFrame);
            for (const CityOrder& o : c->orders().slot)
                if (o.serial && o.kind == CityVoiceKind::Siren) {
                    if (t > 1 && t < 5) { before += o.drive.pitch; ++nb; }
                    if (t > 7 && t < 11) { after += o.drive.pitch; ++na; }
                    if (std::fabs(t - 6) < 0.02f) nearest = o.pan;
                }
            for (int k = 0; k < kPerFrame; ++k) pcm.push_back(block[2 * k] + block[2 * k + 1]);
        }
        before /= (float)nb; after /= (float)na;
        check(before > 1.08f && after < 0.93f && nearest > 0.5f, "asked for: coming over going", before / after);
        // The two notes take turns every half a second or so; four seconds hold as much of each.
        const float in = crossings(pcm, kCityRate, 5 * kCityRate), out = crossings(pcm, 7 * kCityRate, 11 * kCityRate);
        check(in > 1.08f * out, "heard: coming over going", in / out);
    }
    // Two minutes at the start, two under the railway, two by the river: into 16 bits on
    // top of nothing, a frame at a time, uneven frames.
    double ms = 0, seconds = 0;
    struct Walk { const char* name; Vec3 from, go; float hour; };
    const Walk walks[] = { { "walk_fifth_avenue_noon", kSpawn, Vec3(0, 0, -1.4f), 12.2f }, { "walk_under_the_el_evening", Vec3(439, 1.7f, -470), Vec3(0, 0, 1.4f), 17.5f },
                           { "walk_river_morning", Vec3(757, 1.7f, -90), Vec3(0, 0, 1.4f), 9.0f }, { "drive_at_four", Vec3(-60, 1.2f, -700), Vec3(0, 0, 13), 4.2f } };
    for (const Walk& k : walks) {
        auto c = std::make_unique<CitySound>();
        c->init(city, 8);
        Town w;
        w.t = 40;
        w.carCount = (int)(90 * cityDay(k.hour).traffic);
        std::vector<short> pcm;
        Vec3 ear = k.from;
        const float length1 = wav ? 60.0f : 25.0f;
        for (int i = 0; (float)i * kFrame < length1; ++i) {
            const int frames = kPerFrame + (i % 3 - 1) * 97;
            const float dt = (float)frames / (float)kCityRate;
            ear += k.go * dt;
            w.step(dt, ear);
            CityFeed f = w.feed(ear, k.hour);
            f.vel = k.go; f.wind = 6;
            c->update(f, dt);
            const size_t at = pcm.size();
            pcm.resize(at + (size_t)frames * 2, 0);
            const auto t0 = std::chrono::steady_clock::now();
            c->mixInto(&pcm[at], frames);
            ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            seconds += dt;
        }
        double e = 0;
        int peak = 0, bang = 0;
        for (size_t i = 2; i < pcm.size(); ++i) { e += (double)pcm[i] * pcm[i]; peak = std::max(peak, std::abs((int)pcm[i])); bang = std::max(bang, std::abs(pcm[i] - pcm[i - 2])); }
        const double rms = std::sqrt(e / (double)pcm.size()) / 32767.0;
        std::printf("  %s  %-28s rms %.3f  peak %.3f  largest step %.3f\n", rms > 0.01 && rms < 0.2 && peak < 32600 && bang < 9000 ? "ok  " : "FAIL", k.name, rms, peak / 32767.0, bang / 32767.0);
        failed += !(rms > 0.01 && rms < 0.2 && peak < 32600 && bang < 9000);
        if (wav) writeWav(k.name, pcm);
    }
    check(ms / seconds < 25.0, "the mix, ms per second of sound", ms / seconds);
}

} // namespace

int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    director(city);
    places(city);
    hours(city);
    walls(city);
    sound(city, argc > 1 && !std::strcmp(argv[1], "wav"));
    std::printf("%d failed, %.1f s, a CitySound is %zu KB\n", failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), sizeof(CitySound) / 1024);
    return failed != 0;
}
