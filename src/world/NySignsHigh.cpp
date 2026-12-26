// NySignsHigh.cpp - the rules above the street: letters on roofs, paint on blind
// walls, bills at their feet, banners on lamp posts.
#include "NySignsSpace.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using nyhouse::House;
using nyhouse::Kind;
namespace {

void roofs(SignSite& c) {
    std::vector<Vec3> stood;
    for (const House& h : c.town.houses()) {
        if (h.kind != Kind::Midrise && h.kind != Kind::Tower && h.kind != Kind::Warehouse) continue;
        const nyhouse::Tier& top = h.top();
        Dice g(h.seed * 97u + 3u);
        const float high = top.hi.y;
        if (high < 14 || high > 75) continue;
        for (int i : { 0, 2, 3 }) {
            const nyhouse::Side s = c.town.side(h, h.tiers.size() - 1, i);
            if (s.half < 5 || !g.chance(.16f + .30f * squareness(s.f.o))) continue;
            const Wall edge(nyhouse::Frame(Vec3(s.f.o.x, high, s.f.o.z), s.f.n));
            const Vec3 street = edge.at(0, 0, 14);
            if (!s.street && !nyhouse::Town::roadway(street.x, street.z)) continue;
            bool alone = true;
            for (const Vec3& p : stood) alone = alone && length(p - edge.o) > 90;
            if (!alone) continue;
            const float size = std::min(3.0f, std::max(1.5f, .06f * high)), half = std::min(s.half - .8f, 9.0f), legs = .9f + .02f * high;
            const std::string name = roofName(g, h.kind == Kind::Warehouse);
            const Look look = h.kind == Kind::Warehouse ? Look::Heavy : g.chance(.5f) ? Look::Deco : Look::Slab;
            const float run = .5f * std::min(2 * half - .3f, widthOf(name, look, size)) + .25f;
            if (signtype::fit(name.c_str(), signtype::face(look), 2 * half - .3f, size) < 1.1f) continue;
            const float depth = .8f + .6f * (legs + size);
            if (!c.space.free(edge, -run, run, 1.15f, legs + size + .2f, -depth, -.3f)
                || !c.space.free(edge, -run, run, .15f, 1.15f, -.7f, -.42f)) continue;
            if (!c.town.clear(edge.at(0, .5f * (legs + size) + .3f, -.55f) - edge.half(run, .5f * (legs + size) - .2f, .2f),
                edge.at(0, .5f * (legs + size) + .3f, -.55f) + edge.half(run, .5f * (legs + size) - .2f, .2f))) continue;
            Inks k = c.inks(edge.o);
            k.big = &c.sky.at(edge.o);
            static const Vec3 gas[5] = { tube::red, tube::red, tube::orange, tube::white, tube::teal };
            roofLetters(k, edge, name, half, size, legs, look, gas[g.n(5)]);
            c.space.take(edge, -run, run, 0, legs + size, -depth, -.3f);
            stood.push_back(edge.o);
            ++c.n.roofs;
            break;
        }
    }
}

// The largest board that fits a blind wall between what stands against it.
bool boardOn(const SignSite& c, const nyhouse::Side& s, const Wall& w, Dice& g, float hx, float hy, float& x, float& y) {
    for (int t = 0; t < 7; ++t) {
        x = t < 1 ? 0 : g.in(-1, 1) * (s.half - .35f - hx);
        const float foot = c.town.beside(s, -x - hx, -x + hx) + .35f;                    // the kit's x runs the other way
        const float room = s.high - .5f - foot - 2 * hy;
        if (room < 0) continue;
        y = foot + hy + (t & 1 ? g.f() * room : .8f * room);
        const Vec3 a = w.at(x - hx, y - hy, .12f), b = w.at(x + hx, y + hy, 2.2f);
        if (c.space.free(w, x - hx, x + hx, y - hy, y + hy, .015f, 1.6f)
            && c.town.clear(Vec3(std::min(a.x, b.x), a.y, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), b.y, std::max(a.z, b.z)))) return true;
    }
    return false;
}

void walls(SignSite& c) {
    int next = 3, old = 0;
    std::vector<std::pair<Vec3, int>> done;
    for (const House& h : c.town.houses()) {
        Dice g(h.seed * 53u + 11u);
        const nyhouse::Tier& t = h.tiers[0];
        for (int i = 1; i < 4; ++i) {
            nyhouse::Side s = c.town.side(h, 0, i);
            if (!s.blind || s.half < 2.6f || t.lo.y > 1) continue;
            const Wall w(s.f);
            // Somebody has to be able to see it: a road within forty metres before it.
            bool seen = false;
            for (float d = 4; d < 40 && !seen; d += 3) { const Vec3 p = w.at(0, 0, d); seen = nyhouse::Town::roadway(p.x, p.z); }
            for (float d : { -14.0f, 14.0f }) { const Vec3 p = w.at(d + (d < 0 ? -s.half : s.half), 0, 1.0f);
                seen = seen || nyhouse::Town::roadway(p.x, p.z); }
            if (!seen) continue;
            const bool brick = nyBase(t.skin) == NySkin::Brick;
            const float share = s.half * s.high > 60 ? .75f : .5f;
            float x = 0, y = 0;
            const bool paint = h.kind != Kind::Brownstone && h.kind != Kind::Tower;
            if (paint && g.chance(share)) {
                bool hung = false;
                for (float k : { .92f, .72f, .52f, .38f, .28f }) {
                    const float hx = std::min(k * s.half, 9.0f), hy = std::min({ .5f * k * s.high, hx * 1.35f, 8.0f });
                    if (hx < 1.9f || hy < 1.25f) break;
                    if (!boardOn(c, s, w, g, hx, hy, x, y)) continue;
                    int which = next;
                    for (int q = 0; q < kMurals; ++q, ++which) { bool fresh = true;
                        for (const auto& d : done) fresh = fresh && !(d.second == which % kMurals && length(d.first - w.o) < 200); if (fresh) break; }
                    mural(c.inks(w.o), w.to(x, y, 0), which, hx, hy, g);
                    c.space.take(w, x - hx, x + hx, y - hy, y + hy, 0, .5f);
                    done.push_back({ w.o, which % kMurals }); next = which + 5; ++c.n.murals; hung = true;
                    break;
                }
                if (hung) continue;
            }
            if (brick && g.chance(.6f)) {
                for (float k : { .85f, .62f, .45f, .34f }) {
                    const float hx = std::min(k * s.half, 6.5f), hy = hx * .52f;
                    if (hx < 1.8f) break;
                    if (!boardOn(c, s, w, g, hx, hy, x, y)) continue;
                    ghostAdvert(c.inks(w.o), w.to(x, y, 0), old++ % ghostCount(), hx, hy, t.tint, g);
                    c.space.take(w, x - hx, x + hx, y - hy, y + hy, 0, .5f);
                    ++c.n.ghosts;
                    break;
                }
            }
        }
        // Bills at eye level, where a blind wall comes down to the pavement.
        for (int i = 0; i < 4; ++i) {
            const nyhouse::Side s = c.town.side(h, 0, i);
            if (!s.blind || !s.street || t.lo.y > 1 || !g.chance(.7f)) continue;
            const Wall w(s.f);
            const float hx = std::min(4.0f, s.half - .5f), x = g.in(-1, 1) * (s.half - .4f - hx);
            if (hx < 1 || !c.space.free(w, x - hx, x + hx, .7f, 2.1f, .012f, .6f)) continue;
            posterRow(c.inks(w.o), w.to(x, 0, 0), hx, .85f, 1.95f, g);
            c.space.take(w, x - hx, x + hx, .7f, 2.1f, 0, .1f);
            ++c.n.bills;
        }
    }
}

void banners(SignSite& c) {
    int i = 0;
    for (const NyBlock& b : c.city.blocks()) for (const CityLamp& l : b.lamps) {
        if (l.pos.y < 6 || (++i) % 3) continue;
        const Vec3 foot(l.pos.x, 0, l.pos.z);
        // The cloth hangs towards the houses, across the way people go.
        Vec3 in;
        float best = 1e9f;
        for (const Vec3& d : { Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1) }) for (float r = 1; r < 5; r += .5f) {
            const Vec3 p = foot + d * r; if (nyhouse::Town::roadway(p.x, p.z) && r < best) { best = r; in = -d; } }
        if (best > 4) continue;
        const Wall w(foot + kUpward * 4.35f, cross(kUpward, in));   // cross(n, up) is then `in`
        if (!c.space.free(w, .20f, .84f, -.86f, .86f, -.04f, .04f)) continue;
        const Inks k = c.inks(foot);
        k.mid->own(foot, [&] { postBanner(k, w, hoodAt(foot.x, foot.z)); });
        c.space.take(w, .20f, .84f, -.86f, .86f, -.04f, .04f);
        ++c.n.banners;
    }
}
} // namespace

void hangHigh(SignSite& c) { roofs(c); walls(c); banners(c); }

} // namespace nysign
} // namespace pm
