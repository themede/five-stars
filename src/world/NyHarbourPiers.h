// NyHarbourPiers.h - what every pier is built with. NyHarbour.cpp owns the Quay;
// the ferry terminal, the dock and the ship each have a file.
#pragma once
#include "NyHarbour.h"
#include "NyHarbourKit.h"

namespace pm {
namespace nyharbour {
using namespace nykit;

const Vec3 kTimber(.30f, .23f, .16f), kPile(.13f, .10f, .08f), kRailing(.05f, .08f, .085f), kGranite(.44f, .43f, .41f),
           kWhite(.68f, .68f, .65f), kBlack(.05f, .055f, .06f), kPane(.045f, .06f, .075f);

struct Quay {
    const NewYork& city;
    NyDetail& d;
    NyPatches big{ 90.0f, 0.0f }, fine{ 70.0f, 150.0f };
    uint32_t rng = 0x51D3u;
    std::vector<std::pair<float, float>> doors;       // the stretches of the walk the entries take up

    SimpleMeshData& of(const Vec3& p, NySkin s) { return big.at(p).of(s); }
    SimpleMeshData& small(const Vec3& p, NySkin s) { return fine.at(p).of(s); }

    // A deck at kDeck on piles, boarded across its length (or a slab of concrete), with its solid.
    void deck(float x0, float x1, float z0, float z1, bool boards, const Vec3& col, bool alongX = true);
    // Six steps over the promenade's railing, a landing, and a board with the pier's name.
    void entry(float z, float half, const char* name, const Vec3& paint);
    // Railings along an axis with openings, given in metres from `a`.
    void railRun(const Vec3& a, const Vec3& b, const std::vector<std::pair<float, float>>& gaps);
    void bollard(const Vec3& at);
    void rope(const Vec3& a, const Vec3& b, float sag);
    void piles(const Vec3& a, const Vec3& b, float every, float top, float r = .20f);
    // Steps from the deck down into the water, along `dir`, for a swimmer to come up.
    void waterStairs(const Vec3& top, const Vec3& dir, float wide);
};
void buildFerryTerminal(Quay& q);
void buildCargoDock(Quay& q);
void buildMuseumShip(Quay& q, const Vec3& middle);      // bow to the east
}
} // namespace pm
