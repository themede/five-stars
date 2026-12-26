#include "UnderTrouble.h"
#include <algorithm>
#include <cmath>
#include "../world/NyUnder.h"
#include "../world/NyUnderWays.h"

namespace pm {
using namespace nysub;
namespace {
uint32_t mix(uint32_t a, uint32_t b) {
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
    h ^= h >> 15; h *= 0x85EBCA77u; h ^= h >> 13; h *= 0xC2B2AE3Du; h ^= h >> 16;
    return h;
}
float unitOf(uint32_t v) { return (float)(v & 0xFFFFFFu) / 16777216.0f; }
template <int N> const char* pick(const char* const (&all)[N], uint32_t h) { return all[h % (uint32_t)N]; }
std::string titled(const char* name) {               // CARRIAGE GATE -> Carriage Gate
    std::string s = name;
    for (size_t i = 0; i < s.size(); ++i) if (s[i] >= 'A' && s[i] <= 'Z' && i && s[i - 1] != ' ') s[i] = (char)(s[i] + 32);
    return s;
}
constexpr double kHoldEase = 14.0;                    // as NySubwayLine.cpp slows and starts them
}

void UnderTrouble::make(UnderIll ill, int service, double at, double stand) {
    const std::vector<int>& stops = services()[(size_t)service].stops;
    m_events.push_back({ ill, service, at, stand, stops[mix((uint32_t)at, (uint32_t)service) % stops.size()] });
    m_holds.resize(services().size());
    m_holds[(size_t)service].push_back({ at, stand });
    setHolds(service, m_holds[(size_t)service]);
}

void UnderTrouble::update(double seconds, float dt, float hour, int day, bool weekend, float rain) {
    const int n = (int)services().size();
    if (m_next.empty()) {
        m_next.resize((size_t)n);
        for (int k = 0; k < n; ++k) m_next[(size_t)k] = seconds + 90.0 + 500.0 * unitOf(mix((uint32_t)(day * 7 + k), 3u));
    }
    if (day != m_day) {
        m_day = day;
        for (int i = 0; i < stationCount(); ++i) if (shaftOf(i).any) {
            const uint32_t h = mix((uint32_t)day * 37u, (uint32_t)i + 900u);
            for (int lane = 0; lane < 2; ++lane) setLaneBroken(i, lane, unitOf(h) < 0.22f && (int)(h >> 25 & 1u) == lane);
        }
    }
    // The express goes home at midnight and for the weekend; the local does its work.
    const bool express = !weekend && hour > 5.8f && hour < 23.6f;
    for (int k = 0; k < n; ++k) if (services()[(size_t)k].inner && k != watched) setRunning(k, express);
    m_express = express;
    // Rain takes a quarter of an hour of the game to find its way down, and longer to be pumped out.
    m_flood += clampf((rain > 0.45f ? rain : 0.0f) - m_flood, -dt / 500.0f, dt / 160.0f);
    for (int k = 0; k < n; ++k) {
        if (seconds < m_next[(size_t)k]) continue;
        const uint32_t h = mix((uint32_t)(int64_t)seconds, (uint32_t)k + 77u);
        const float u = unitOf(h), wet = m_flood;
        const double at = seconds + 12.0;
        const bool night = hour < 5.0f;
        if (wet > 0.4f && u < 0.55f) make(UnderIll::Water, k, at, 25.0 + 50.0 * unitOf(mix(h, 1)));
        else if (u < 0.30f) make(UnderIll::Signals, k, at, 15.0 + 40.0 * unitOf(mix(h, 1)));
        else if (u < 0.45f) make(UnderIll::Doors, k, at, 10.0 + 12.0 * unitOf(mix(h, 1)));
        else if (u < 0.57f) make(night ? UnderIll::WorkTrain : UnderIll::Sick, k, at, 35.0 + 35.0 * unitOf(mix(h, 1)));
        else if (u < 0.65f) make(UnderIll::Dog, k, at, 25.0 + 20.0 * unitOf(mix(h, 1)));
        else if (u < 0.72f) make(UnderIll::Power, k, at, 80.0 + 50.0 * unitOf(mix(h, 1)));
        // else nothing: a good quarter of an hour
        m_next[(size_t)k] = at + 60.0 + (wet > 0.4f ? 200.0 : 420.0) + 500.0 * unitOf(mix(h, 2));
    }
}

const UnderTrouble::Event* UnderTrouble::now(int service, double seconds) const {
    for (size_t i = m_events.size(); i-- > 0;) {
        const Event& e = m_events[i];
        if (e.service == service && seconds > e.at + 0.6 * kHoldEase && seconds < e.at + 1.5 * kHoldEase + e.stand) return &e;
        if (e.at < seconds - 1000.0) break;
    }
    return nullptr;
}
bool UnderTrouble::dark(int service, double seconds) const {
    const Event* e = now(service, seconds);
    return e && e->ill == UnderIll::Power && seconds > e->at + 1.1 * kHoldEase && seconds < e->at + kHoldEase + e->stand - 2.0;
}
float UnderTrouble::water(int station) const {
    // The old line's pumps are the weak ones, the vault at Hamilton Green lies lowest; the deep tubes have good ones.
    const Station& t = stationAt(station);
    if (t.layout == Layout::Deep) return 0.0f;
    const float ready = station == 4 ? 0.0f : 0.15f + 0.6f * unitOf(mix((uint32_t)station, 5150u));
    return 0.30f * saturate((m_flood - ready) * 3.0f);
}
int UnderTrouble::shutStair(int day, int station) {
    const uint32_t h = mix((uint32_t)day * 101u, (uint32_t)station + 40u);
    if (unitOf(h) > 0.24f) return -1;
    std::vector<int> own;
    for (int i = 0; i < (int)allStairs().size(); ++i) if (allStairs()[(size_t)i].station == station) own.push_back(i);
    return own.size() < 2 ? -1 : own[(h >> 8) % own.size()];          // never the only one
}

// ================================ the loudspeaker =================================
std::string underGarble(const std::string& text, float clear, uint32_t seed) {
    static const char* const kNoise[] = { "kssh", "mrrf", "ghhk", "brrz", "...", "wub", "fzzt", "nnnh" };
    std::string out;
    size_t i = 0;
    uint32_t n = 0;
    bool lost = false;
    while (i < text.size()) {
        const size_t e = std::min(text.find(' ', i), text.size());
        const std::string w = text.substr(i, e - i);
        // It goes in stretches, not word by word.
        const float u = unitOf(mix(seed, ++n));
        lost = lost ? u > 0.25f + 0.55f * clear : u > 0.35f + 0.65f * clear;
        if (!out.empty()) out += ' ';
        if (!lost) out += w;
        else if (w.size() > 5 && unitOf(mix(seed, n + 500u)) < 0.5f) { out += w.substr(0, 2); out += pick(kNoise, mix(seed, n + 90u)); }
        else out += pick(kNoise, mix(seed, n + 91u));
        i = e + (e < text.size());
    }
    return out;
}

namespace {
const char* letter(int service) { return services()[(size_t)service].letter; }
std::string change(int station, int but) {           // the other services of the same place
    std::string s;
    for (int q : UnderWays::joined(UnderWays::root(station)))
        for (int k = 0; k < (int)services().size(); ++k) {
            const std::vector<int>& v = services()[(size_t)k].stops;
            if (k == but || !running(k) || std::find(v.begin(), v.end(), q) == v.end() || s.find(letter(k)) != std::string::npos) continue;
            s += s.empty() ? "" : ", "; s += letter(k);
        }
    return s;
}
}
std::string UnderWords::arriving(int train, int bound, uint32_t h) {
    const int k = serviceOf(train);
    const std::string to = titled(stationAt(bound).name), what = std::string(letter(k)) + (services()[(size_t)k].inner ? " express" : " train");
    return h % 3u == 0 ? "The " + what + " to " + to + " is now arriving. Please stand away from the platform edge."
         : h % 3u == 1 ? "A " + to + " bound " + what + ". Let the passengers off first."
                       : "Attention. The next train is a " + what + " for " + to + ".";
}
std::string UnderWords::late(const UnderTrouble::Event& e, uint32_t h) {
    static const char* const why[(int)UnderIll::Count] = { "signal trouble", "a sick passenger", "a door that will not close", "a dog on the tracks", "a work train that is not finished", "a loss of current", "water on the tracks" };
    const std::string k = letter(e.service), at = titled(stationAt(e.near_).name);
    return h & 1u ? "Because of " + std::string(why[(int)e.ill]) + " at " + at + " the " + k + " is running late in both directions. We are sorry."
                  : "The " + k + " is delayed. We have " + why[(int)e.ill] + " at " + at + ". Please be patient.";
}
std::string UnderWords::idle(int station, int day, bool weekend, float flood, uint32_t h) {
    const int stair = UnderTrouble::shutStair(day, station);
    if (flood > 0.35f && h % 2u) return "Mind the steps, they are wet. So is everything else.";
    if (stair >= 0 && h % 3u == 0) return "One stair to the street is closed today. Please use the other one.";
    if (weekend && lineOf(stationAt(station).line).ns && stationAt(station).line == kEighth && h % 3u) return "There is no express this weekend. The K makes all stops. It always does.";
    if (shaftOf(station).any && (!laneGoes(station, 0, 0) || !laneGoes(station, 1, 0)) && h % 2u) return "One moving stair is being mended. It is now a stair.";
    static const char* const all[] = {
        "Do not hold the doors. The train behind you is full of people like you.",
        "A brown glove has been found. One. It is at the booth.",
        "Smoking, spitting and accordions need a permit.",
        "Keep your belongings where you can see them, and yourself behind the yellow line.",
        "If you see something left behind, tell somebody in a uniform.",
        "Would the owner of the tuba please come back to the platform." };
    return pick(all, h);
}
std::string UnderWords::leaving(int train, int next, uint32_t h) {
    const int k = serviceOf(train), bound = -1;
    (void)bound;
    const std::string s = titled(stationAt(next).name), c = change(next, k);
    std::string out = "Next stop, " + s + ".";
    if (!c.empty()) out += " Change there for the " + c + ".";
    if (h % 4u == 0) out += " Stand clear of the doors.";
    return out;
}
std::string UnderWords::coming(int train, int station, uint32_t h) {
    const std::string s = titled(stationAt(station).name);
    const std::vector<int>& v = services()[(size_t)serviceOf(train)].stops;
    if (station == v.front() || station == v.back()) return s + ". Last stop. Everybody off, please. Everybody.";
    return s + (h & 1u ? ". This is " + s + "." : ". Watch the gap.");
}
std::string UnderWords::stuck(const UnderTrouble::Event& e, uint32_t h) {
    static const char* const power[] = { "We have no current, folks. The lamps are on the battery. Nobody touch anything.", "It will come back on. It always has." };
    static const char* const any[] = {
        "We are being held here. We'll be moving when we're moving.", "Folks, there is a train ahead of us, and one ahead of that.",
        "I know as much as you do, ladies and gentlemen. A little less, some of you have windows.", "Thank you for your patience. Those who have some left." };
    if (e.ill == UnderIll::Power) return pick(power, h);
    if (e.ill == UnderIll::Dog && h % 2u) return "There is a dog on the track. He is not in a hurry.";
    if (e.ill == UnderIll::Water && h % 2u) return "There is water ahead. We are not a boat.";
    return pick(any, h);
}

} // namespace pm
