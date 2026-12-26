#include "NyFacades.h"
#include "NyFacadesItems.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace nyfront;
namespace {

constexpr float kBulkRange = 240.0f, kFineRange = 125.0f;

const char* const kShops[] = { "DELI", "BAKERY", "TAILOR", "BOOKS", "LIQUOR", "PIZZA", "SHOES", "PAWN", "KEYS", "CAFE", "RADIOS", "DRUGS",
                               "FLORIST", "CIGARS", "LAUNDRY", "BARBER", "NOODLES", "HATS", "TOYS", "MEATS", "FISH", "OPTICIAN" };
const char* const kBlades[] = { "HOTEL", "GARAGE", "PARKING", "DINER", "BOWLING", "LOFTS", "RECORDS", "DANCE", "BILLIARDS", "THEATRE" };

class Fronts {
public:
    Fronts(const NewYork& city, NyDetail& out) : m_city(city), m_town(city), m_out(out) {}

    void run() {
        for (const House& h : m_town.houses()) if (!h.shop) one(h);
        m_bulk.into(m_out);
        m_fine.into(m_out);
    }

private:
    void one(const House& h) {
        Dice g(h.seed ^ 0x51F15EEDu);
        const Vec3 mid = h.tiers.front().mid();
        Pen bulk{ m_bulk.at(mid), m_out }, fine{ m_fine.at(mid), m_out };
        const Side front = m_town.side(h, 0, 0);
        const Bays bays = baysOf(h.tiers.front(), 0);
        switch (h.kind) {
        case Kind::Brownstone: rowHouse(h, front, bays, bulk, fine, g, true); break;
        case Kind::Tenement:
        case Kind::Strip:      rowHouse(h, front, bays, bulk, fine, g, false); break;
        case Kind::Warehouse:  warehouse(h, front, bays, bulk, fine, g); break;
        case Kind::Midrise:    midrise(h, front, bays, bulk, fine, g); break;
        default:               tower(h, front, bays, bulk, fine, g); break;
        }
        for (int i = 2; i < 4; ++i) {
            const Side s = m_town.side(h, 0, i);
            if (s.blind) partyWall(h, s, bulk, fine, g);
        }
    }

    // Window coolers: never on the ground floor, never behind a balcony.
    void coolers(const Side& s, const Bays& b, Pen& p, Dice& g, float share, int most) {
        for (int r = 0; r < b.floors && most > 0; ++r)
            for (int i = 0; i < b.cols && most > 0; ++i) {
                if (!g.chance(share) || std::fabs(b.x(i) - b.balcony) < 1.25f + b.w) continue;
                cooler(p.metal(), s.f, b.x(i), b.y(r) - b.h, b.w, kPale * g.in(.6f, 1.05f));
                --most;
            }
    }

    // Nobody's wall stands forward of this one here: a neighbour out on the building
    // line has windows in his side, and they should not look into a bracket.
    bool open(const Side& s, float x) const {
        const Vec3 a = s.f.at(x - 1.0f, 2.0f, .05f), b = s.f.at(x + 1.0f, s.high - 1.0f, .45f);
        return m_town.clear(Vec3(std::min(a.x, b.x), a.y, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), b.y, std::max(a.z, b.z)));
    }

    // ---- tenements and brownstones ------------------------------------------
    void rowHouse(const House& h, const Side& front, const Bays& b, Pen& bulk, Pen& fine, Dice& g, bool brown) {
        const Tier& t = h.tiers.front();
        // The layout has put a plain bar of cornice here. These are its brackets.
        const Vec3 metal = brown ? t.tint * .62f : Vec3(.17f, .20f, .19f);
        const NySkin skin = brown ? NySkin::Brownstone : NySkin::Metal;
        const float under = front.high - (brown ? .485f : .735f);
        const int look = brown && g.chance(.10f) ? 3 : g.n(3);             // now and then dentils instead
        auto brackets = [&](const Side& s, const Bays& w, float under) {
            if (look == 3) { dentils(fine.of(skin), s.f, -s.half + .1f, s.half - .1f, under - .03f, .55f, metal * 1.1f); return; }
            for (int i = 0; i <= w.cols; ++i) {
                const float edge = s.half - .15f, x = clampf(w.pier(i), -edge, edge);
                if ((i == 0 || i == w.cols) && !open(s, x)) continue;
                console(fine.of(skin), s.f, x, under + .02f, look == 0 ? .85f : .55f, .38f, look == 1 ? .15f : .10f, metal * 1.1f);
            }
        };
        // Plenty of them were scraped clean in the fifties; keep those that face each other mixed.
        if (g.chance(brown ? .17f : .31f)) brackets(front, b, under);
        const Vec3 trim = lerp(t.tint, Vec3(.56f, .50f, .42f), .55f);
        const int belts = std::max(0, g.n(7) - 4);
        for (int r = 1; r <= belts && r < b.floors; ++r) {
            // From one end of the house to the other, or right under the top floor only.
            const int row = belts == 1 ? b.floors - 1 : r * (b.floors - 1) / belts;
            if (row > 0) belt(fine.of(NySkin::Stone), front.f, front.half, b.base + b.step * (float)row, trim);
        }
        if (g.chance(brown ? .03f : .07f))                      // terracotta panels under the windows
            for (int r = 1; r < b.floors; ++r)
                for (int i = 0; i < b.cols; ++i)
                    if (std::fabs(b.x(i) - b.balcony) > 1.3f + b.w)
                        sheet(fine.of(NySkin::Stone), front.f, b.x(i), b.y(r) - b.h - .33f, .055f, b.w * .8f, .13f, trim * .9f);
        if (g.chance(.15f)) {
            const float x = (front.half - .20f) * (g.chance(.5f) ? 1.0f : -1.0f);
            if (open(front, x)) downpipe(fine.metal(), front.f, x, .22f, under - .95f, g.chance(.5f) ? kIron * 1.6f : metal);
        }
        coolers(front, b, fine, g, brown ? .006f : .014f, 3);
        if (!brown && b.balcony < 1e8f && front.street && h.out.x != 0.0f && g.chance(.55f)) escape(fine.metal(), front.f, b, g.n(2));

        // A corner house shows a second side; the cornice goes round with it.
        for (int i = 2; i < 4; ++i) {
            const Side s = m_town.side(h, 0, i);
            if (s.blind || !s.street) continue;
            const Bays w = baysOf(t, i);
            crate(bulk.of(skin), s.f, 0, s.high - .23f, .18f, s.half + .02f, .26f, .30f, metal, Hung);
            brackets(s, w, s.high - .49f);
            coolers(s, w, fine, g, .03f, 3);
            if (g.chance(.12f)) quoins(fine.of(NySkin::Stone), s.f, s.half, 3.4f, s.high - 1.4f, trim);
        }
        // A sign over the shop, if CityRender has given this house one.
        const int v = std::abs(t.facade.variant);
        const bool shop = v % 4 == 2 || v % 3 == 1;
        if (!shop || !front.street || !g.chance(h.out.x != 0.0f ? .30f : .02f)) return;
        const float x = b.pierBy(g.in(-.7f, .7f) * front.half);
        hangingSign(fine, front.f, x, 3.75f, kShops[(m_shop += 5) % (int)(sizeof(kShops) / sizeof(kShops[0]))], g);
    }

    // ---- warehouses ---------------------------------------------------------
    void warehouse(const House& h, const Side& front, const Bays& b, Pen& bulk, Pen& fine, Dice& g) {
        const Tier& t = h.tiers.front();
        if (front.street) loadingFront(fine, front.f, front.half, front.high, m_firm++, g);
        const bool ribs = g.chance(.25f);
        for (int i = 0; i < 4; ++i) {
            const Side s = m_town.side(h, 0, i);
            if (!s.street) continue;
            const Bays w = i == 0 ? b : baysOf(t, i);
            // Brick piers between every other bay, tied by a corbelled head.
            if (ribs)
                for (int k = 0; k <= w.cols; k += 2) {
                    const float x = clampf(w.pier(k), -s.half + .20f, s.half - .20f);
                    crate(fine.of(NySkin::Brick), s.f, x, .5f * (w.base + .1f + s.high - .3f), .07f, .17f, .5f * (s.high - .4f - w.base), .10f, t.tint * .93f, Cheeks);
                }
            crate(bulk.of(NySkin::Brick), s.f, 0, s.high + .30f, .10f, s.half - .01f, .30f, .14f, t.tint * 1.08f, Front | Top | Bottom);
            if (!ribs && g.chance(.5f))
                for (int k = 1; k < w.cols; k += 4) star(fine.metal(), s.f, w.pier(k), w.y(1), .035f, .16f, kIron);
            if (g.chance(.25f)) downpipe(fine.metal(), s.f, (s.half - .55f) * (g.chance(.5f) ? 1.0f : -1.0f), .22f, s.high - .9f, kIron * 1.5f);
            coolers(s, w, fine, g, .02f, 2);
        }
        if (g.chance(.09f)) hoist(fine, front.f, b.pier(b.cols / 2), front.high - .25f);
        if (front.street && front.half > 5.6f && g.chance(.4f)) standpipe(fine, front.f, 5.12f);
    }

    // ---- flats and offices --------------------------------------------------
    void heads(const House& h, size_t tier, int look, Pen& bulk, Pen& fine, Dice& g) {
        const Tier& t = h.tiers[tier];
        const bool stone = t.skin == NySkin::Stone;
        const Vec3 col = stone ? t.tint * 1.05f : lerp(t.tint, Vec3(.56f, .51f, .43f), .75f);
        const Side s[4] = { m_town.side(h, tier, 0), m_town.side(h, tier, 1), m_town.side(h, tier, 2), m_town.side(h, tier, 3) };
        for (int i = 0; i < 4; ++i) {
            if (!s[i].street) continue;
            if (look == 2) { decoCrest(bulk, s[i].f, s[i].half, s[i].high + .02f, col, NySkin::Stone, g); continue; }
            // The front one turns the corner; those beside it stop at the wall.
            float e0 = 0, e1 = 0;
            if (i < 2)
                for (int k = 2; k < 4; ++k)
                    if (s[k].street) (dot(s[k].f.n, s[i].f.r) > 0 ? e1 : e0) = .72f;
            cornice(bulk, fine, s[i].f, s[i].half, e0, e1, s[i].high, baysOf(t, i), h.kind == Kind::Tower || s[i].half > 12.0f ? 3 : 1, col, NySkin::Stone);
        }
    }

    void midrise(const House& h, const Side& front, const Bays& b, Pen& bulk, Pen& fine, Dice& g) {
        const Tier& t = h.tiers.front();
        const int look = g.n(3);
        for (size_t i = 0; i < h.tiers.size(); ++i) heads(h, i, i + 1 < h.tiers.size() && look == 2 ? 1 : look, bulk, fine, g);
        const Vec3 trim = lerp(t.tint, Vec3(.56f, .51f, .43f), .7f);
        for (int i = 0; i < 4; ++i) {
            const Side s = m_town.side(h, 0, i);
            if (!s.street) continue;
            const Bays w = i == 0 ? b : baysOf(t, i);
            coolers(s, w, fine, g, .018f, 3);
            if (nyBase(t.skin) == NySkin::Brick && (h.seed & 0x1F00u) == 0) quoins(fine.of(NySkin::Stone), s.f, s.half, 4.4f, s.high - .5f, trim);
        }
        if (!front.street) return;
        if (g.chance(.25f)) standpipe(fine, front.f, g.chance(.5f) ? 1.74f : -1.74f);
        const int number = 10 + 2 * g.n(240);
        if (g.chance(.30f) && free(h, front)) canopy(fine, front.f, number, g);
        else if (g.chance(.2f)) address(fine, front, number);
        if (h.out.x != 0.0f && front.half > 5.0f && g.chance(.30f)) {
            const char* word = kBlades[(m_blade += 3) % (int)(sizeof(kBlades) / sizeof(kBlades[0]))];
            bladeSign(bulk, front.f, (front.half - .25f) * (g.chance(.5f) ? 1.0f : -1.0f), 5.6f, std::min(front.high - 8.0f, 9.5f), word, g);
        } else if (g.chance(.12f)) {
            flagpole(fine, front.f, b.pierBy(1.2f), 4.75f, g.n(3));
        }
    }

    void address(Pen& p, const Side& s, int number) {
        char text[8];
        std::snprintf(text, sizeof text, "%d", number);
        crate(p.metal(), s.f, 0, 3.59f, .09f, .62f, .25f, .09f, kIron, Hung);
        letters(p.metal(), s.f, 0, 3.42f, .195f, .34f, text, Vec3(.50f, .38f, .14f), Letters::Flat, .17f);
    }

    // Is the pavement in front of the door free of trees, lamps and boxes?
    bool free(const House& h, const Side& s) const {
        const NyBlock& b = m_city.blocks()[(size_t)h.block];
        auto off = [&](const Vec3& p) {
            const Vec3 d = p - s.f.o;
            return std::fabs(dot(d, s.f.r)) > 1.9f || dot(d, s.f.n) > 5.5f || dot(d, s.f.n) < 0.0f;
        };
        for (const NyTree& t : b.trees) if (!off(t.pos)) return false;
        for (const CityLamp& l : b.lamps) if (!off(l.pos)) return false;
        for (const CityFixture& f : b.fixtures) if (!off(f.base)) return false;
        return true;
    }

    void tower(const House& h, const Side& front, const Bays& b, Pen& bulk, Pen& fine, Dice& g) {
        for (int i = 0; i < 4 && h.glass; ++i) {                // a steel lip where stone has a cornice
            const Side s = m_town.side(h, 0, i);
            if (s.street) crate(bulk.metal(), s.f, 0, s.high + .30f, .20f, s.half - .01f, .10f, .24f, kZinc, Hung);
        }
        if (!h.glass) heads(h, 0, 1, bulk, fine, g);
        if (!front.street) return;
        const int flags = front.half > 14.0f ? 3 : 2, look = g.n(3);
        if (g.chance(.33f))
            for (int i = 0; i < flags; ++i)
                flagpole(fine, front.f, b.pierBy(((float)i - .5f * (float)(flags - 1)) * 4.5f), 4.75f, i == flags / 2 ? 0 : look);
        if (g.chance(.5f)) standpipe(fine, front.f, 1.74f);
        address(fine, front, 100 + 10 * g.n(130));
    }

    // ---- party walls --------------------------------------------------------
    // Walk along the wall, find where it stands clear of the neighbour, and dress
    // each such length: this is what is seen over the lower roofs of any block.
    void partyWall(const House& h, const Side& s, Pen& bulk, Pen& fine, Dice& g) {
        const int n = std::max(1, (int)(2.0f * s.half / 1.6f));
        const float step = 2.0f * s.half / (float)n;
        std::vector<float> floor((size_t)n);
        for (int i = 0; i < n; ++i) floor[(size_t)i] = m_town.beside(s, -s.half + step * (float)i + .05f, -s.half + step * (float)(i + 1) - .05f);
        for (int i = 0; i < n; ) {
            int k = i + 1;
            while (k < n && std::fabs(floor[(size_t)k] - floor[(size_t)i]) < .2f) ++k;
            const float low = floor[(size_t)i], x0 = -s.half + step * (float)i + .3f, x1 = -s.half + step * (float)k - .3f;
            i = k;
            if (s.high - low > 1.8f && x1 - x0 > 2.0f) stretch(h, s, x0, x1, low, bulk, fine, g);
        }
    }

    void stretch(const House& h, const Side& s, float x0, float x1, float low, Pen& bulk, Pen& fine, Dice& g) {
        const Vec3 brick = h.tiers.front().tint;
        const float y0 = low < 1.0f ? 0.0f : low, open = s.high - y0;
        // Upright things first, from the front backwards; what is left is for paint.
        float x = x0 + g.in(.8f, 2.5f);
        float from = x0, best0 = x0, best1 = x0;
        const int breasts = g.chance(.23f) ? 1 : 0;
        for (int i = 0; i < breasts && x + .8f < x1; ++i) {
            const float half = g.in(.45f, .7f);
            breast(open > 5.0f ? bulk : fine, s.f, x + half, y0, s.high + g.in(1.3f, 2.4f), half, brick * g.in(.86f, 1.12f), g);
            if (x - from > best1 - best0) { best0 = from; best1 = x; }
            from = x + 2.0f * half;
            x = from + g.in(5.0f, 9.0f);
        }
        if (x1 - from > 1.6f && g.chance(.07f)) {
            const float at = x1 - .5f;
            flue(fine.metal(), s.f, at, y0, s.high + g.in(1.4f, 2.2f));
            x1 = at - .5f;
        }
        if (x1 - from > best1 - best0) { best0 = from; best1 = x1; }

        // The neighbour's own parapet hides the first metre above his roof.
        const float hid = y0 > 0.0f ? y0 + 1.05f : y0 + 2.6f;
        const float clear = s.high - hid;
        if (best1 - best0 > 5.5f && clear > 1.2f && g.chance(clear > 3.0f ? .36f : .02f)) {
            const float w = std::min(.5f * (best1 - best0) - .3f, 5.5f), hh = std::min(.5f * clear - .12f, w * .36f);
            ghostSign(bulk, s.f, .5f * (best0 + best1), hid + .5f * clear, w, hh, brick, m_ghost++, g);
            return;
        }
        // Otherwise mends: new brick, raw cement, a window somebody closed up.
        const int n = 2 + (int)(clear * (best1 - best0) / 14.0f);
        for (int i = 0; i < std::min(n, 2) && best1 - best0 > 1.6f && clear > .5f; ++i) {
            const float w = std::min(g.in(.4f, 1.5f), .45f * (best1 - best0)), hh = std::min(g.in(.3f, 1.0f), .46f * clear);
            const float px = g.in(best0 + w, best1 - w), py = g.in(hid + hh, s.high - hh);
            const int look = g.n(3);
            patch(fine.of(look == 1 ? NySkin::Plaster : NySkin::Brick), s.f, px, py, w, hh, .022f + .010f * (float)i,
                  look == 1 ? Vec3(.34f, .32f, .29f) : look == 0 ? brick * g.in(.65f, .85f) : lerp(brick, Vec3(.46f, .32f, .24f), .6f));
        }
        if (g.chance(.3f) && clear > .8f && best1 - best0 > 1.4f) grille(fine.metal(), s.f, g.in(best0 + .5f, best1 - .5f), g.in(hid + .3f, s.high - .3f), .28f, .20f);
    }

    const NewYork& m_city;
    Town m_town;
    NyDetail& m_out;
    NyPatches m_bulk{ 80.0f, kBulkRange }, m_fine{ 80.0f, kFineRange };
    int m_shop = 0, m_blade = 0, m_firm = 3, m_ghost = 0;
};

} // namespace

void buildNyFacades(const NewYork& city, const RoadNet&, NyDetail& out) { Fronts(city, out).run(); }

} // namespace pm
