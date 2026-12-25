// Where he may have got to: a cloud of guesses. See CityPoliceWorks.h.
//
// Sixty-four men who might be him set out from where he was seen last, each his own way
// over the pavements, some into doors and down stairs. A guess an officer looks at and
// does not find him in is wrong, and becomes a doubt somewhere else. So those who search
// go to where they have not been yet, further out with every minute, and need no hint.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace { constexpr int kGuesses = 64; constexpr float kSearch[6] = { 20.0f, 25.0f, 45.0f, 75.0f, 110.0f, 150.0f }; }

void PoliceWorks::guessPlace(PoliceGuess& g, const Vec3& at, const Vec3& way) {
    g = PoliceGuess();
    g.pos = at;
    g.pace = rnd(1.2f, 5.0f);
    // The nearest pavement that goes his way.
    float best = 1e9f;
    for (int i : paves) {
        const WalkEdge& e = walk->edge(i);
        const Vec3 a = walk->node(e.a).pos, d = walk->node(e.b).pos - a;
        const float t_ = saturate(dot(at - a, d) / std::max(lengthSq(d), .01f)), away = lengthXZ(a + d * t_ - at) + rnd(0.0f, 9.0f);
        if (away < best) { best = away; g.edge = i; g.t = t_; g.dir = dot(d, way) + rnd(-3.0f, 3.0f) * length(d) >= 0.0f ? 1.0f : -1.0f; }
    }
}
void PoliceWorks::guessBegin() {
    searchLast = kSearch[std::clamp(level, 0, 5)] * tuning->patience;
    guess.assign((size_t)kGuesses, PoliceGuess());
    paves.clear();
    const float reach = 60.0f;
    for (int i = 0; i < walk->edgeCount(); ++i) {
        const WalkEdge& e = walk->edge(i);
        if (lengthXZ((walk->node(e.a).pos + walk->node(e.b).pos) * .5f - last) < reach + e.length * .5f) paves.push_back(i);
    }
    std::vector<Vec3> hide;                               // where he may be sitting still
    for (const PoliceDoor& d : ground.doors()) if (lengthXZ(d.in - last) < 45.0f) hide.push_back(d.in);
    for (const PoliceStation& s : ground.stations()) if (lengthXZ(s.at - last) < 60.0f) hide.push_back(s.at);
    for (size_t i = 0; i < guess.size(); ++i) {
        guessPlace(guess[i], last, lastVel);
        if (!hide.empty() && i % 5 == 0) { guess[i].pos = hide[(size_t)dice((int)hide.size())]; guess[i].hidden = true; }
    }
    if (last.y < -.8f) for (size_t i = 0; i < guess.size(); i += 2) { guess[i].pos = last; guess[i].hidden = true; }
}
void PoliceWorks::guessStep() {
    if (stance != PoliceStance::Search) return;
    if (!seenNow) searchFor += kDt * (hunters() ? 1.0f : .8f);
    if (searchFor >= searchLast) { standDown(false); return; }
    if (guess.empty()) return;
    // An eighth of them a step.
    const int n = (int)guess.size();
    const float dt = kDt * 8.0f;
    for (int i = (int)(steps % 8); i < n; i += 8) {
        PoliceGuess& g = guess[(size_t)i];
        if (!g.hidden && g.edge >= 0) {
            const WalkEdge& e = walk->edge(g.edge);
            g.t += g.dir * g.pace * dt / std::max(e.length, .5f);
            if (g.t < 0.0f || g.t > 1.0f) {
                const int at = g.t < 0.0f ? e.a : e.b;
                int next = -1, seen_ = 0;
                for (int k : paves) if (k != g.edge && (walk->edge(k).a == at || walk->edge(k).b == at) && rnd() < 1.0f / (float)++seen_) next = k;
                if (next < 0) { g.dir = -g.dir; g.t = clampf(g.t, 0.0f, 1.0f); g.pace = rnd(1.0f, 2.0f); }
                else { g.edge = next; g.dir = walk->edge(next).a == at ? 1.0f : -1.0f; g.t = g.dir > 0 ? 0.0f : 1.0f; }
            }
            const WalkEdge& k = walk->edge(g.edge);
            g.pos = lerp(walk->node(k.a).pos, walk->node(k.b).pos, saturate(g.t));
            g.pace = std::max(1.2f, g.pace - .05f * dt);
        }
        for (const PoliceMan& m : men) {
            if (!m.up() || m.part == PolicePart::None) continue;
            const Vec3 d = g.pos - m.pos;
            const float away = lengthXZ(d);
            if (away > 24.0f || std::fabs(d.y) > 3.0f || (away > 4.0f && std::fabs(wrapPi(std::atan2(d.x, d.z) - m.yaw - m.lookYaw)) > 1.1f) || !ground.sees(m.eye(), g.pos + Vec3(0, 1.4f, 0))) continue;
            // Not here. Then rather where another guess is.
            const PoliceGuess& o = guess[(size_t)dice(n)];
            g = o; g.dir = rnd() < .5f ? -g.dir : g.dir; g.pace = rnd(1.0f, 3.5f); g.weight = 1.0f;
            break;
        }
    }
}
bool PoliceWorks::guessBest(const PoliceMan& m, Vec3& out) {
    if (guess.empty()) { out = last; return ground.settle(out, .32f, 2.0f); }
    float best = -1.0f;
    for (int k = 0; k < 14; ++k) {
        const PoliceGuess& g = guess[(size_t)dice((int)guess.size())];
        const float away = lengthXZ(g.pos - m.pos) + 3.0f * std::fabs(g.pos.y - m.pos.y);
        if (away < 5.0f) continue;
        float w = 1.0f / (away + 18.0f);
        for (const PoliceMan& o : men) if (o.here && o.id != m.id && o.part == PolicePart::Comb) { const float d = lengthXZ(o.post - g.pos); if (d < 16.0f) w *= .2f + .05f * d; }
        if (w > best) { Vec3 p = g.pos; if (ground.settle(p, .32f, 1.5f)) { best = w; out = p; } }
    }
    return best > 0.0f;
}
float PoliceWorks::radius() const {
    if (stance == PoliceStance::Hunt) return 12.0f;
    if (stance != PoliceStance::Search) return 0.0f;
    return clampf(16.0f + 1.6f * std::min(blind, 60.0f), 16.0f, 90.0f);
}

} // namespace pm
