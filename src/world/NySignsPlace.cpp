// NySignsPlace.cpp - the rules at street level: which windows are shops, whose,
// and what may stand before them.
#include "NySignsSpace.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using nyhouse::House;
using nyhouse::Kind;
namespace {
bool sellsFood(const Trade& t) { return t.dress == Dress::Curtain || t.goods == Goods::Tables; }

// Goods leave at least two metres to walk in; what stands out further asks more.
float pavement(const Wall& w) {
    for (float z = 1.5f; z < 9; z += .25f) { const Vec3 p = w.at(0, 0, z); if (nyhouse::Town::roadway(p.x, p.z)) return z; }
    return 9;
}

// One window with its name. False when something was built over it.
bool front(SignSite& c, const House& h, const Wall& wall, float middle, float half, int panes, bool byDoor, bool tower, Dice& g) {
    const Wall w = wall.to(middle, 0, 0);
    Space& s = c.space;
    // a hoarding, a stair, another part's own shop
    if (!s.free(w, -half * .9f, half * .9f, .6f, 2.0f, .16f, .95f)) { ++c.n.refused; return false; }
    ++c.n.fronts;
    Inks k = c.inks(w.o);
    const Quarter q = quarterOf(h, w.o);
    const float walk = pavement(w), sq = squareness(w.o);
    const Span span{ w, half, panes, tower, tower ? 2.78f : 2.75f, tower ? 3.90f : 3.57f, tower ? .158f : .178f };
    const float y0 = span.name0, y1 = span.name1, z = span.nameZ;
    if (g.chance(q == Theatre ? .01f : q == Poor ? .08f : .045f)) {                      // nobody in it
        toLet(k, w.to(half * (panes > 2 ? 0 : .5f), 1.55f, .064f), g);
        if (half > 1.9f && s.free(w, -half, half, .8f, 2.0f, .116f, .5f)) { posterRow(k, w.to(0, 0, .112f), half * .8f, .60f, 1.14f, g); ++c.n.bills;
            }
        ++c.n.toLet;
        return true;
    }
    if (sq > .5f && w.n.x != 0 && walk > 4.2f && half > 2.0f) {     // a playhouse: the marquee, bills in its window
        bool alone = true;
        for (const Vec3& o : c.playhouses) alone = alone && length(o - w.o) > 26;
        const float mh = std::min(half + .3f, 3.2f), deep = 2.4f, m0 = 3.28f, m1 = 4.42f, gap = .50f;
        if (alone && s.free(w, -mh - .05f, mh + .05f, m0, m1 + .9f, gap, gap + deep + .2f)) {
            marquee(k, w.to(0, 0, gap - .12f), playing(g), mh, deep, m0, m1);
            s.take(w, -mh - .05f, mh + .05f, m0, m1 + .9f, gap, gap + deep + .2f);
            for (int p = 0; p < 3; ++p) c.props.put(c.props.only(Props::Bulbs, p), w, 0, .5f * (m0 + m1), gap + deep, mh / 2.6f, 1, p);
            posterRow(k, w.to(0, 0, .112f), half * .94f, .75f, 1.65f, g);
            c.playhouses.push_back(w.o);
            ++c.n.marquees; ++c.n.lamps;
            return true;
        }
    }
    const Shop shop = c.names.next(q, w.o.x, w.o.z, 2 * half);
    const Trade& t = trades()[(size_t)shop.trade];
    unsigned parts = 0;
    const float deep = tower ? .40f : .30f;                                        // a box sign's face, its tubes and lamps
    float x0 = -half - .03f, x1 = half + .03f;
    // Beside something that hangs there already the board is cut shorter, never pushed through it.
    for (int i = 0; i < 4 && x1 - x0 > 1.6f && !s.free(w, x0, x1, y0, y1, z, z + deep); ++i) { const float cut = .22f * half;
        if (s.free(w, x0 + cut, x1, y0, y1, z, z + deep)) x0 += cut; else if (s.free(w, x0, x1 - cut, y0, y1, z, z + deep)) x1 -= cut;
        else { x0 += .5f * cut; x1 -= .5f * cut; } }
    if (s.free(w, x0, x1, y0, y1, z, z + deep)) {
        Span n = span;
        n.wall = w.to(.5f * (x0 + x1), 0, 0); n.half = .5f * (x1 - x0) - .06f;
        n.rich = g.chance(c.share * (sq > .2f ? 1.0f : w.n.x != 0 ? .45f : .08f));
        n.lit = g.chance(.55f * sq + .30f * t.night);
        const bool ticker = tower && sq > .55f && half > 1.7f && g.chance(.45f);
        if (ticker) {                                               // the news runs under the name
            const float hb = std::min(n.half, 4.0f), high = hb / 16;
            n.name0 = y0 + 2 * high + .10f;
            CityScreenPanel p;
            p.mid = n.wall.at(0, y0 + high + .03f, z + .13f); p.right = n.wall.u; p.half = hb; p.high = high; p.shape = cityscreen::Band;
            p.spot = cityscreen::Spot::Square; p.id = c.n.names; p.range = 130;
            box(skin(k.mid, NySkin::Ironwork), n.wall, 0, y0 + high + .03f, z + .06f, hb + .05f, high + .04f, .06f, hue::iron);
            c.screens.push_back(p);
        }
        shopFront(k, n, shop, (unsigned)FrontPart::Name);
        s.take(w, x0, x1, y0, y1, z, z + deep);
        ++c.n.names;
        // The brightest boards throw light on the pavement; few, or the lamps drown.
        if ((t.make == Make::Neon || t.make == Make::Box) && half > 1.8f && g.chance(.05f + .5f * sq) && c.n.lamps < 110) {
            CityLamp l;
            const Vec3 col = t.make == Make::Neon ? tube::of((int)(shop.seed % 8)) : lerp(t.board, hue::white, .5f);
            l.pos = w.at(0, 3.0f, 1.25f); l.color = lerp(col * (1 / std::max({ col.x, col.y, col.z })), Vec3(1, .85f, .7f), .25f); l.intensity = 48;
            l.range = 8.5f; l.outerDeg = 75;
            c.out.lamps.push_back(l);
            ++c.n.lamps;
        }
    }
    const bool busy = tower || h.kind == Kind::Midrise || h.kind == Kind::Strip || w.n.x != 0;        // avenues, and big houses on side streets
    if (g.chance(c.share * (busy ? .34f : .14f)) && s.free(w, -half, half, 2.17f, 2.31f, 1.05f, 1.10f)) { parts |= (unsigned)FrontPart::Valance;
        ++c.n.awnings; }
    const bool screen = (t.dress == Dress::Phones || t.dress == Dress::Dolls || t.dress == Dress::Blinds) && half > 1.0f && g.chance(.5f);
    if (screen) {
        const float pw = half / (float)panes, hx = std::min(.55f, pw - .09f);
        CityScreenPanel p;
        p.mid = w.at(half - pw, 1.98f, .066f); p.right = w.u; p.half = hx; p.high = hx * 9 / 16; p.shape = cityscreen::Wide;
        p.spot = cityscreen::Spot::Shop; p.id = c.n.fronts; p.range = 38;
        c.screens.push_back(p);
    }
    c.props.put(c.props.window(shop.trade, panes, screen), w, 0, 0, 0, half / (kPane * (float)panes));
    ++c.n.windows;
    Span cloth = span;
    cloth.rich = busy;
    shopFront(k, cloth, shop, parts);
    // ---- on the pavement
    float taken = -1e9f;
    if (t.goods != Goods::None && t.goods != Goods::Board && t.goods != Goods::Pole && walk > 2.9f && g.chance(.72f)) {
        const float gh = std::min(1.25f, half);
        for (float x : { half - gh, gh - half, 0.0f }) {
            if (gh < .8f || !s.free(w, x - gh, x + gh, .08f, 1.7f, .135f, .84f)) continue;
            const int m = c.props.stand(shop.trade, (int)(shop.seed >> 3) % 2);
            c.props.put(m, w, x, 0, .02f, gh / 1.25f, 1, 0);
            for (const NewYork::Solid& b : c.props.solids[m]) c.out.solids.push_back({
                w.at(x + b.center.x * -gh / 1.25f, b.center.y, b.center.z + .02f), w.half(b.half.x * gh / 1.25f, b.half.y, b.half.z), b.surface,
                false, false });
            s.take(w, x - gh, x + gh, .08f, 1.7f, .135f, .84f);
            taken = x; ++c.n.goods;
            break;
        }
    }
    if (g.chance(t.goods == Goods::Board ? .8f : sellsFood(t) ? .35f : .08f) && walk > 3.6f) {
        const float x = taken > 0 ? -half * .8f : half * .8f;
        if (s.free(w, x - .30f, x + .30f, .08f, 1.1f, 1.05f, 1.75f)) {
            const int m = c.props.sandwich(shop.trade, 0);
            c.props.put(m, w, x, 0, 1.40f);
            c.out.solids.push_back({ w.at(x, .5f, 1.40f), w.half(.24f, .5f, .30f), Surface::Wood, false, false });
            s.take(w, x - .30f, x + .30f, .08f, 1.1f, 1.05f, 1.75f);
            ++c.n.boards;
        }
    }
    // ---- beside the window
    const float in = middle > 0 ? -1.0f : 1.0f;                     // the way to the door
    if (tower && byDoor && sellsFood(t) && g.chance(.6f)
        && s.free(w, in * (half + .30f) - .17f, in * (half + .30f) + .17f, 1.2f, 1.75f, .01f, .10f)) {
        menuCase(k, w.to(in * (half + .30f), 1.48f, .012f), t, shop.name, g); ++c.n.menus; }
    if (t.goods == Goods::Pole) {
        const float x = -in * (half + .20f);
        if (s.free(w, x - .14f, x + .14f, 1.35f, 2.15f, .115f, .42f)) { barberPole(k, w, x, 1.78f);
            c.props.put(c.props.only(Props::Stripes, 0), w, x, 1.42f, .28f, 1, 1, (int)shop.seed);
            s.take(w, x - .14f, x + .14f, 1.3f, 2.3f, .1f, .42f); ++c.n.poles; }
    }
    // ---- and over it, for those who come along the wall
    const Bay up = bayOver(h, middle, half);
    if (up.ok && g.chance(.08f + .20f * t.night + .35f * sq)) {
        const bool rich = q == Theatre || q == Fine;
        Blade b = (Blade)g.n((int)Blade::Count);
        if (b == Blade::Bulbs && !rich) b = Blade::Neon;
        if ((b == Blade::Neon || b == Blade::Bulbs || b == Blade::Arrow) && t.night < .2f) b = g.chance(.5f) ? Blade::Shield : Blade::Column;
        const BladeSize z2 = bladeSize(b, shop.name, up.most);
        const float x = up.x, reach = .20f + z2.wide, r = .5f * z2.thick + .06f;
        const bool blink = t.night > .4f && g.chance(.3f);
        if (!blink && z2.high > 1.0f && reach < walk - .7f && s.free(w, x - r, x + r, up.y, up.y + z2.high + .1f, .16f, reach + .05f)) {
            bladeSign(k, w.to(x, up.y, 0), b, t, shop.name, z2, g);
            s.take(w, x - r, x + r, up.y, up.y + z2.high + .1f, .16f, reach + .05f);
            ++c.n.blades;
        } else if (up.most > 1.5f && walk > 2.6f && blink && s.free(w, x - .15f, x + .15f, up.y, up.y + 1.5f, .16f, 1.35f)) {
            blinkerCase(k, w.to(x, up.y, 0));
            c.props.put(c.props.only(Props::Blink, 0), w, x, up.y, 0, 1, 1, (int)shop.seed);
            s.take(w, x - .15f, x + .15f, up.y, up.y + 1.5f, .16f, 1.35f);
            ++c.n.blinkers;
        }
    }
    return true;
}
} // namespace

// The pier over a shop where a sign can stick out: between two windows, over the
// ground floor, off the balconies.
Bay bayOver(const House& h, float middle, float half) {
    const nyhouse::Bays b = nyhouse::baysOf(h.tiers[0], 0);
    Bay r;
    float best = 1e9f;
    for (int i = 1; i < b.cols; ++i) {
        const float x = -b.pier(i);                                 // the kit counts from the other side
        if (std::fabs(x - middle) > half + .5f || (b.balcony < 1e8f && std::fabs(-b.balcony - x) < 1.35f)) continue;
        const float d = std::fabs(std::fabs(x - middle) - .6f * half);
        if (d < best) { best = d; r.x = x - middle; r.ok = true; }
    }
    const float top = h.tiers[0].hi.y - h.tiers[0].lo.y;
    r.y = h.kind == Kind::Tower ? 4.35f : 3.75f;
    r.most = std::min(6.2f, top - r.y - .6f);
    r.ok = r.ok && r.most > 1.2f;
    return r;
}

void hangFronts(SignSite& c) {
    for (const House& h : c.town.houses()) {
        const CityFacade& f = h.tiers[0].facade;
        if (h.shop || f.kind == CityFacade::Campus || f.upper || !(f.faces & 1)) continue;
        const nyhouse::Side side = c.town.side(h, 0, 0);
        if (!side.street || side.blind) continue;
        const Wall w(side.f);
        const bool tower = f.kind == CityFacade::Tower;
        const int variant = std::abs(f.variant);
        const float sign = side.f.r.x + side.f.r.z, inner = tower ? 1.90f : 1.34f, edge = tower ? .36f : .48f, room = side.half - edge - inner;
        Dice g(h.seed * 31u + 7u);
        // The stone parapet of an areaway stands under one of the windows (CityRender).
        if (f.kind == CityFacade::Brownstone && f.detail) c.space.take(w, .55f * side.half * sign - .73f, .55f * side.half * sign + .73f, 0, .59f,
            .05f, 1.08f);
        if (room > 1.2f) for (int s : { -1, 1 }) {
            if (!(tower || variant % 4 == 2 || (variant % 3 == 1 && (float)s * sign < 0))) continue;
            // One long window is several shops: the wall between two of them stands behind a glazing bar.
            const float all = .5f * room - .115f, centre = -(float)s * (inner + .5f * room);
            const int panes = std::max(2, (int)(all * 1.8f));
            const float pw = all / (float)panes;
            for (int at = 0; at < panes; ) {
                const int left = panes - at;
                int m = left <= 5 ? left : 3 + g.n(3);
                if (left - m == 1) --m;
                const float x = centre + pw * (float)(2 * at + m - panes);
                front(c, h, w, x, pw * (float)m - (m < panes ? .05f : 0), m, centre > 0 ? at == 0 : at + m == panes, tower, g);
                at += m;
            }
        }
        if (!tower || side.half < 3.6f) continue;
        const float walk = pavement(w);
        // A clock by the door of a bank or a watchmaker.
        const float x = g.chance(.5f) ? 1.62f : -1.62f, y = 4.75f;
        if (g.chance(.16f) && walk > 3 && c.space.free(w, x - .2f, x + .2f, y - .6f, y + .85f, .12f, kClockOut + kClockRadius + .1f)) {
            static const char* const maker[5] = { "OSTRADA", "WELTRIN", "CITY LIFE", "HALLORAN", "KUPPEL" };
            Inks k = c.inks(w.o);
            clockCase(k, w.to(x, y, 0), maker[g.n(5)]);
            for (float e : { 1.0f, -1.0f }) {
                const Wall face = w.to(x, y, kClockOut).side(e);
                c.props.put(c.props.only(Props::HourHand, 0), face, 0, 0, kClockThick);
                c.props.put(c.props.only(Props::MinuteHand, 0), face, 0, 0, kClockThick + .006f);
            }
            c.space.take(w, x - .2f, x + .2f, y - .6f, y + .85f, .12f, kClockOut + kClockRadius + .1f);
            ++c.n.clocks;
        }
    }
}

} // namespace nysign
} // namespace pm
