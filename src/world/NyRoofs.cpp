#include "NyRoofs.h"
#include "NyRoofsItems.h"
#include "NyHomesPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace nyroof;
namespace {

// Three distances. Crowns are always there; what shapes a roof against the sky
// goes at 240 m; what only somebody on the next roof can make out, at 125 m.
constexpr float kBulkRange = 240.0f, kFineRange = 125.0f;

const Vec3 kDirs[4] = { Vec3(0, 0, 1), Vec3(1, 0, 0), Vec3(0, 0, -1), Vec3(-1, 0, 0) };

class Roofs {
public:
    Roofs(const NewYork& city, NyDetail& out) : m_town(city), m_out(out), m_tall(city.blocks().size()) {}

    void run() {
        for (const House& h : m_town.houses()) {
            if (h.block != m_block) { m_block = h.block; m_lastCoat = m_lastCube = -1; m_crown[0] = m_crown[1] = -1; }
            one(h);
        }
        for (NyPart& p : m_tall) if (!p.empty()) m_out.parts.push_back(std::move(p));
        m_bulk.into(m_out);
        m_fine.into(m_out);
    }

private:
    // Somebody's home is on this roof, with a parapet of its own.
    static bool lived(const Tier& t) {
        for (int k = 0; k < kHomes; ++k)
            for (const HomeRoomPlan& r : homePlan((HomeKind)k).rooms)
                if (r.lo.y > t.hi.y - 1.0f && r.lo.y < t.hi.y + 1.5f && r.lo.x < t.hi.x && r.hi.x > t.lo.x && r.lo.z < t.hi.z && r.hi.z > t.lo.z) return true;
        return false;
    }
    struct Fittings { bool cube = false, tank = false; Town::Box cubeBox{}, tankBox{}; };
    Fittings fittings(const Tier& t) const {
        std::vector<Town::Box> in;
        m_town.boxesIn(Vec3(t.lo.x + .4f, t.hi.y + 1.0f, t.lo.z + .4f), Vec3(t.hi.x - .4f, t.hi.y + 12.0f, t.hi.z - .4f), in);
        Fittings f;
        for (const Town::Box& b : in) {
            if (b.body) continue;
            const Vec3 s = b.hi - b.lo;
            if (b.round) { f.tank = true; f.tankBox = b; }
            else if (std::fabs(s.y - 2.6f) < .01f && std::fabs(s.x - 2.6f) < .01f) { f.cube = true; f.cubeBox = b; }
        }
        return f;
    }

    // One of n, but not the one next door has.
    static int other(Dice& g, int n, int& last) {
        int k = g.n(n);
        if (k == last) k = (k + 1 + g.n(n - 1)) % n;
        return last = k;
    }

    // Most stairs come up under a sloping hood or a bare lid; the rest have more to them.
    int hoodOr(Dice& g, bool row) {
        const float k = g.f();
        const int look = k < .36f ? 0 : k < (row ? .94f : .65f) ? 3 : k < (row ? .97f : .90f) ? 1 : 2;
        return m_lastCube = look == m_lastCube && look != 3 ? 3 : look;
    }

    void one(const House& h) {
        Dice g(h.seed);
        const Tier& t = h.top();
        const Vec3 mid = t.mid();
        Pen bulk{ m_bulk.at(mid), m_out }, fine{ m_fine.at(mid), m_out };
        for (size_t i = 0; i + 1 < h.tiers.size(); ++i) terrace(h, i, bulk, fine, g);
        Fittings has = fittings(t);
        if (h.kind == Kind::Tower && top(h, has, g)) return;

        Plan r = roofPlan(m_town, h);
        const bool row = h.kind == Kind::Brownstone || h.kind == Kind::Tenement || h.kind == Kind::Strip;
        // Bare tar is only one of the things a New York roof is covered with.
        static const Vec3 kCoats[5] = { { .30f, .31f, .32f }, { .22f, .10f, .075f }, { .44f, .44f, .42f }, { .16f, .17f, .16f }, { .27f, .24f, .20f } };
        const int c = other(g, 8, m_lastCoat);
        if (c < 5) coat(bulk, r, kCoats[c] * g.in(.85f, 1.1f));
        static const Vec3 kCaps[4] = { { .40f, .36f, .29f }, { .36f, .17f, .11f }, { .25f, .25f, .25f }, { .52f, .50f, .46f } };
        if (row && h.kind != Kind::Warehouse) (void)g.f();               // the draw that once left most rows without one
        if (h.kind != Kind::Warehouse) {
            Copes sides;
            for (int i = 0; i < 4; ++i) {
                const Side s = m_town.side(h, h.tiers.size() - 1, i);
                sides.n[i] = s.f.n;
                const float next = m_town.beside(s, -s.half + .3f, s.half - .3f);
                sides.over[i] = next > t.hi.y - 1.0f ? -.004f : .06f;
                sides.none[i] = next > t.hi.y + .9f;            // a taller house: its wall closes this side, and its windows look over
            }
            if (!lived(t)) coping(row ? fine : bulk, t, sides, .06f + .012f * (float)(h.seed & 3u), kCaps[(h.seed >> 3) & 3u], h.seed);
        }
        if (g.chance(.33f)) seams(fine, r, g, t.hi.x - t.lo.x < t.hi.z - t.lo.z);
        // In a few places the layout's tank stands in its stair head: leave that be.
        if (has.cube && has.tank && has.cubeBox.lo.x < has.tankBox.hi.x + .3f && has.cubeBox.hi.x > has.tankBox.lo.x - .3f &&
            has.cubeBox.lo.z < has.tankBox.hi.z + .3f && has.cubeBox.hi.z > has.tankBox.lo.z - .3f) has.cube = has.tank = false;
        // A sign wants the front edge, so it chooses first.
        signs(h, r, bulk, g);
        if (has.cube) bulkhead(row ? fine : bulk, r, has.cubeBox, hoodOr(g, row || h.kind == Kind::Warehouse), g);
        if (has.tank) tank(fine, has.tankBox, t.hi.y, g, g.chance(.20f));
        switch (h.kind) {
        case Kind::Brownstone: brownstone(h, r, fine, g); break;
        case Kind::Tenement:
        case Kind::Strip:      tenement(h, r, bulk, fine, g); break;
        case Kind::Warehouse:  warehouse(h, r, bulk, fine, g); break;
        default:               midrise(h, r, bulk, fine, g, has.tank); break;
        }
    }

    // ---- small things found on any roof -------------------------------------
    void stack(const House& h, Plan& r, Pen& p, Dice& g) {
        // On a party wall, where the flues of both houses are.
        const Vec3 n = cross(kUp, h.out) * (g.chance(.5f) ? 1.0f : -1.0f);
        const int pots = g.chance(.25f) ? 3 : 2;
        const float w = .22f + .22f * (float)pots;
        Vec3 at;
        if (!r.edge(g, n, w + .1f, .75f, at)) return;
        const float high = g.in(1.3f, 2.3f);
        const Frame f(at, n);
        const Vec3 brick = h.top().tint * g.in(.75f, .95f);
        if (h.kind != Kind::Warehouse && g.chance(.75f)) plainChimney(p, f, .5f, high, 1 + g.n(2), brick);
        else chimney(p, f, w, .30f, high, pots, brick);
        p.solid(f, 0, .5f * high, 0, .5f, .5f * high, .30f, Surface::Stone);
    }
    void vents(Plan& r, Pen& p, Dice& g, int n, float fancy = 1.0f) {
        Vec3 at;
        for (int i = 0; i < n; ++i)
            if (r.find(g, .45f, .45f, at)) vent(p, Frame(at, kDirs[g.n(4)]), g.chance(fancy) ? g.n(4) : 4, g.in(.8f, 1.15f));
    }
    void lights(Plan& r, Pen& p, Dice& g, int n, float w, float d) {
        Vec3 at;
        const bool turn = r.x1 - r.x0 > r.z1 - r.z0;
        for (int i = 0; i < n; ++i)
            if (r.find(g, turn ? d : w, turn ? w : d, at)) skylight(p, Frame(at, turn ? kDirs[1] : kDirs[0]), w, d);
    }
    void coolers(Plan& r, Pen& p, Dice& g, int n) {
        // In a row when there is room for one, all facing the same way.
        const Vec3 n0 = kDirs[g.n(4)];
        Vec3 at;
        const float half = .62f * (float)n;
        if (!r.find(g, n0.x != 0.0f ? .55f : half, n0.x != 0.0f ? half : .55f, at)) return;
        const Frame f(at, n0);
        for (int i = 0; i < n; ++i) condenser(p, Frame(f.at(-half + .62f + 1.24f * (float)i, 0, 0), n0), g);
        p.solid(f, 0, .55f, 0, half - .1f, .55f, .45f);
    }
    void sunning(Plan& r, Pen& p, Dice& g, float w, int rows) {
        Vec3 at;                                                // panels look south
        if (r.find(g, w, .75f * (float)rows, at)) solar(p, Frame(at, kDirs[2]), w, rows);
    }
    void sitting(Plan& r, Pen& p, Dice& g, float w, float d) {
        const int k = g.n(4);
        const bool ew = kDirs[k].x != 0.0f;
        Vec3 at;
        if (r.find(g, ew ? d : w, ew ? w : d, at)) garden(p, Frame(at, kDirs[k]), w, d, g);
    }
    void mast(Plan& r, Pen& p, Dice& g) {
        Vec3 at;
        if (r.find(g, .5f, .5f, at)) aerial(p, Frame(at, kDirs[g.n(4)]), g.in(2.2f, 3.6f), g);
    }
    void bowl(Plan& r, Pen& p, Dice& g, float size) {
        Vec3 at;                                                // to the satellites, south
        if (r.find(g, size, size, at)) dish(p, Frame(at, kDirs[2]), size);
    }

    // ---- by kind ------------------------------------------------------------
    void brownstone(const House& h, Plan& r, Pen& p, Dice& g) {
        if (g.chance(.46f)) stack(h, r, p, g);
        if (g.chance(.08f)) lights(r, p, g, 1, .65f, .95f);
        if (g.chance(.015f)) sitting(r, p, g, g.in(1.8f, 2.4f), g.in(1.5f, 2.1f));
        else if (g.chance(.03f)) sunning(r, p, g, g.in(1.4f, 2.2f), 2);
        else if (g.chance(.025f)) hang(r, p, g);
        if (g.chance(.03f)) coolers(r, p, g, 1);
        if (g.chance(.07f)) mast(r, p, g);
        vents(r, p, g, 1, .08f);
    }
    void hang(Plan& r, Pen& p, Dice& g) {
        const bool turn = r.x1 - r.x0 < r.z1 - r.z0;
        const float w = g.in(1.8f, 2.8f);
        Vec3 at;
        if (r.find(g, turn ? .6f : w, turn ? w : .6f, at)) washing(p, Frame(at, turn ? kDirs[1] : kDirs[0]), w, g);
    }
    void tenement(const House& h, Plan& r, Pen& bulk, Pen& p, Dice& g) {
        if (g.chance(.42f)) stack(h, r, p, g);
        if (g.chance(.025f)) {
            Vec3 at;
            const int k = g.n(4);
            const bool ew = kDirs[k].x != 0.0f;
            if (r.find(g, ew ? 1.4f : 1.65f, ew ? 1.65f : 1.4f, at)) loft(bulk, Frame(at, kDirs[k]), g);
        }
        if (g.chance(.045f)) hang(r, p, g);
        if (g.chance(.09f)) lights(r, p, g, 1, .6f, .85f);
        if (g.chance(.015f)) sitting(r, p, g, 2.2f, 1.7f);
        if (g.chance(.12f)) mast(r, p, g);
        if (g.chance(.04f)) bowl(r, p, g, .42f);
        if (g.chance(.05f)) coolers(r, p, g, 1 + g.n(2));
        vents(r, p, g, 1, .08f);
        // The gooseneck at the head of the fire escape.
        if (g.chance(.12f)) {
            const Side s = m_town.side(h, h.tiers.size() - 1, 0);
            const Bays b = baysOf(h.top(), 0);
            const float x = b.balcony < 1e8f ? b.balcony : b.pier(b.cols / 2);
            const Vec3 in = s.f.at(x, s.high, -.55f);
            if (r.open(in.x - .3f, in.z - .3f, in.x + .3f, in.z + .3f))
                parapetLadder(p, Frame(s.f.at(x, s.high + .86f, .45f), h.out), .80f);
        }
    }
    void warehouse(const House& h, Plan& r, Pen& bulk, Pen& p, Dice& g) {
        const bool homes = g.chance(.07f);                      // lofts by now
        if (homes) sitting(r, p, g, g.in(2.6f, 3.6f), g.in(2.0f, 2.6f));
        if (!homes && g.chance(.08f)) handler(r, bulk, g, g.in(1.6f, 2.4f));
        lights(r, p, g, g.chance(.18f) ? 2 : 0, 1.1f, g.in(1.6f, 2.4f));
        if (g.chance(.05f)) sunning(r, bulk, g, g.in(2.4f, 3.6f), 3);
        if (g.chance(.2f)) stack(h, r, bulk, g);
        if (g.chance(.08f)) coolers(r, p, g, 2);
        if (g.chance(.08f)) bowl(r, p, g, .7f);
        vents(r, p, g, 1, .4f);
    }
    void handler(Plan& r, Pen& p, Dice& g, float w) {
        // The machine and the duct from its end go down as one rectangle.
        const float run = g.in(2.0f, 3.6f);
        const int k = g.n(4);
        const bool ew = kDirs[k].x != 0.0f;
        const float deep = .5f * (2.1f + run);
        Vec3 at;
        if (!r.find(g, ew ? deep : w, ew ? w : deep, at)) return;
        const Frame f(at, kDirs[k]);
        airHandler(p, Frame(f.at(0, 0, -deep + 1.05f), f.n), w, g);
        duct(p, Frame(f.at(g.in(-.4f, .4f) * w, 0, -deep + 1.99f), f.n), run);
    }
    void midrise(const House& h, Plan& r, Pen& bulk, Pen& p, Dice& g, bool tanked) {
        if (!tanked || r.area() > 260.0f) {
            Vec3 at;
            const int k = g.n(2), cells = r.area() > 200.0f && g.chance(.5f) ? 2 : 1;
            const float w = 1.6f * (float)cells;
            if (g.chance(.20f) && r.find(g, k ? 1.85f : w, k ? w : 1.85f, at)) coolingTower(bulk, Frame(at, kDirs[k]), cells);
        }
        if (g.chance(.10f)) handler(r, bulk, g, g.in(1.6f, 2.6f));
        if (g.chance(.03f)) sitting(r, bulk, g, g.in(2.4f, 3.4f), g.in(1.8f, 2.6f));
        if (g.chance(.06f)) sunning(r, bulk, g, g.in(2.0f, 3.2f), 3);
        if (g.chance(.07f)) coolers(r, p, g, 2 + g.n(2));
        if (g.chance(.09f)) bowl(r, bulk, g, g.in(.6f, 1.1f));
        if (g.chance(.08f)) lights(r, p, g, 1, .9f, 1.4f);
        if (g.chance(.12f)) mast(r, p, g);
        vents(r, p, g, 1, .5f);
        Vec3 at;
        if (g.chance(.12f) && r.edge(g, h.out, .4f, .8f, at)) {
            const float high = g.in(5.5f, 8.0f);
            pipe(bulk.metal(), at, at + Vec3(0, high, 0), .07f, .04f, kPale, 5);
            const Vec3 side = cross(kUp, h.out);
            flag(bulk.of(NySkin::Plaster), at + Vec3(0, high - .15f, 0) + side * .05f, at + Vec3(0, high - .45f, 0) + side * 2.2f, 1.35f, g.n(3));
        }
    }

    // ---- setbacks -----------------------------------------------------------
    void terrace(const House& h, size_t i, Pen& bulk, Pen& fine, Dice& g) {
        const Tier& t = h.tiers[i];
        const Tier& u = h.tiers[i + 1];
        const Vec3 c = t.mid(), hh = (t.hi - t.lo) * .5f;
        const bool stone = t.skin != NySkin::Metal;
        const Vec3 tint = t.tint * .92f;
        SimpleMeshData& wall = bulk.of(t.skin);
        for (int side = 0; side < 4; ++side) {
            const Side edgeWall = m_town.side(h, i, side);
            const Vec3 n = edgeWall.f.n;
            const bool alongX = n.x == 0.0f;
            const float w = alongX ? hh.x : hh.z, d = alongX ? hh.z : hh.x, own = alongX ? w : w - .30f;
            const Frame f(c, n);
            const Vec3 cap = stone ? Vec3(.55f, .51f, .44f) : kZinc;
            crate(wall, f, 0, .50f, d - .15f, own, .50f, .15f, tint, Front | Back | Top, &cap);
            const float edge = dot(u.mid() - c, n) + (alongX ? .5f * (u.hi.z - u.lo.z) : .5f * (u.hi.x - u.lo.x));
            const float deep = d - .30f - edge;
            // Nothing grows under the windows of a taller neighbour.
            if (deep < 1.3f || m_town.beside(edgeWall, -edgeWall.half + .1f, edgeWall.half - .1f) > t.hi.y + .9f) continue;
            // Green along the edge; on the deep ones a place to sit.
            const float z = d - .30f;
            float x = -w + .7f;
            const bool sit = deep > 2.65f && w > 4.5f && g.chance(.03f);
            if (sit) garden(fine, Frame(f.at(0, 0, z - 1.12f), -n), 2.3f, 1.08f, g);
            while (x < w - 1.6f) {
                const float half = std::min(g.in(1.0f, 2.6f), .5f * (w - .7f - x));
                if (half < .5f) break;
                const float at = x + half;
                if (g.chance(.05f) && !(sit && std::fabs(at) < 2.6f + half))
                    planter(fine, Frame(f.at(at, 0, z - .38f), n), half, g, deep > 2.3f && g.chance(.35f));
                x += 2.0f * half + g.in(.3f, 1.6f);
            }
        }
    }

    // ---- the tops of towers -------------------------------------------------
    bool top(const House& h, const Fittings& has, Dice& g) {
        const Tier& t = h.top();
        const float hx = .5f * (t.hi.x - t.lo.x), hz = .5f * (t.hi.z - t.lo.z);
        // Whatever the layout stood here has to fit inside the crown's first storey.
        auto inside = [&](const Town::Box& b) {
            return b.lo.x > t.lo.x + .42f && b.hi.x < t.hi.x - .42f && b.lo.z > t.lo.z + .42f && b.hi.z < t.hi.z - .42f;
        };
        if ((has.cube && !inside(has.cubeBox)) || (has.tank && !inside(has.tankBox)) || std::min(hx, hz) < 3.0f) return false;
        static const Crown stone[] = { Crown::Ziggurat, Crown::Pyramid, Crown::Dome, Crown::Lantern, Crown::Needle, Crown::Mansard, Crown::Masts };
        static const Crown metal[] = { Crown::Screen, Crown::Wedge, Crown::Drum, Crown::Helipad, Crown::Masts, Crown::Needle };
        int k = -1;
        for (int tries = 0; tries < 12; ++tries) {
            k = (int)(h.glass ? metal[g.n(6)] : stone[g.n(7)]);
            const bool pad = k == (int)Crown::Helipad && (std::min(hx, hz) < 5.5f || m_pads >= 5);
            // Needles belong to the tall ones: everything is a needle otherwise.
            const bool low = k == (int)Crown::Needle && t.hi.y < 85.0f;
            if (k != m_crown[0] && k != m_crown[1] && !pad && !low) break;
        }
        m_crown[1] = m_crown[0];
        m_crown[0] = k;
        if (k == (int)Crown::Helipad) ++m_pads;
        Pen p{ m_tall[(size_t)h.block], m_out };
        crown(p, { Vec3(t.lo.x, t.hi.y, t.lo.z), Vec3(t.hi.x, t.hi.y, t.hi.z), h.above, t.tint, t.skin, h.out, t.hi.y }, (Crown)k, g);
        // The cleaners' machine stands on the setback under the crown.
        if (h.glass && g.chance(.5f) && h.tiers.size() > 1) {
            const Tier& low = h.tiers[h.tiers.size() - 2];
            for (int i = 0; i < 4; ++i) {
                const Side s = m_town.side(h, h.tiers.size() - 2, i);
                const Vec3 a = s.f.at(-2.0f, s.high - 1.0f, .15f), b = s.f.at(2.0f, s.high + 3.0f, 1.5f);
                const float d = std::fabs(dot((h.top().hi - h.top().lo) * .5f, s.f.n)), e = std::fabs(dot((low.hi - low.lo) * .5f, s.f.n));
                if (!s.street || e - d < 2.75f || !m_town.clear(minOf(a, b), maxOf(a, b))) continue;
                Pen q{ m_bulk.at(low.mid()), m_out };
                windowRig(q, Frame(s.f.at(s.half * .55f, s.high + .02f, 0), s.f.n), g);
                break;
            }
        }
        return true;
    }
    static Vec3 minOf(const Vec3& a, const Vec3& b) { return Vec3(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)); }
    static Vec3 maxOf(const Vec3& a, const Vec3& b) { return Vec3(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)); }

    // ---- advertising --------------------------------------------------------
    // Along the avenues now and then, along the two highways one after another.
    void signs(const House& h, Plan& r, Pen& p, Dice& g) {
        const Tier& t = h.top();
        if (h.kind == Kind::Brownstone || h.kind == Kind::Tower || t.hi.y > 46.0f) return;
        for (int i = 0; i < 4; ++i) {
            const Side s = m_town.side(h, h.tiers.size() - 1, i);
            const Vec3 at = s.f.at(0, 0, 0);
            const bool crosstown = h.kind == Kind::Strip && s.f.n.z * (ny::kCrossZ - at.z) > 0.0f;
            const bool drive = s.f.n.x > 0.0f && at.x > 660.0f && at.x < 680.0f;
            const bool avenue = s.street && s.f.n.x != 0.0f;
            if (!crosstown && !drive && !avenue) continue;
            const float apart = crosstown ? 42.0f : drive ? 85.0f : 185.0f;
            bool room = true;
            for (const Vec3& o : m_signs) if (lengthXZ(o - at) < apart) room = false;
            if (!room || g.chance(.35f)) continue;
            const int ad = m_ad;
            const bool open = g.chance(h.kind == Kind::Warehouse ? .55f : .28f);
            Vec3 spot;
            float w = std::min(s.half - .45f, open ? 7.5f : 6.2f);
            bool found = false;
            for (; w > 2.6f && !found; w *= .82f) found = r.edge(g, s.f.n, w, 1.78f, spot);
            if (!found) continue;
            w /= .82f;
            const Frame f(spot + s.f.n * .82f, s.f.n);
            if (open) letterSign(p, f, w, g.in(1.5f, 2.2f), g, ad);
            else {
                const float high = clampf(w * g.in(.70f, .85f), 2.4f, 4.6f), legs = g.in(1.5f, 2.3f);
                billboard(p, f, w, legs, high, ad);
            }
            m_ad = (m_ad + 5) % brandCount();
            m_signs.push_back(at);
            return;
        }
    }

    Town m_town;
    NyDetail& m_out;
    std::vector<NyPart> m_tall;                                 // one a block
    NyPatches m_bulk{ 80.0f, kBulkRange }, m_fine{ 80.0f, kFineRange };
    std::vector<Vec3> m_signs;
    int m_block = -1, m_lastCoat = -1, m_lastCube = -1, m_crown[2] = { -1, -1 }, m_pads = 0, m_ad = 0;
};

} // namespace

void buildNyRoofs(const NewYork& city, const RoadNet&, NyDetail& out) { Roofs(city, out).run(); }

} // namespace pm
