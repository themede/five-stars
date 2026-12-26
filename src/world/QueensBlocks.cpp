// QueensBlocks.cpp - what fills the squares between the third borough's streets.
//
// The same kinds of thing NewYork.cpp lays: boxes for walls, facades for the panes in
// them, trees, lamps and iron along the kerbs. The houses are listed as well, so that
// QueensHomes and QueensAve can put doors, porches and shop windows on them. A named
// place (Queens.h) gets its ground here, paved or grassed, and nothing else.
#include "Queens.h"
#include "NyWalls.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace queens {
namespace {
using S = NySkin;
using Z = NyZone;
const Vec3 kNorth(0, 0, 1), kSouth(0, 0, -1), kEast(1, 0, 0), kWest(-1, 0, 0);

float rnd(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
float pick(uint32_t& s, float a, float b) { return a + (b - a) * rnd(s); }
int   dice(uint32_t& s, int n) { return std::min((int)(rnd(s) * (float)n), n - 1); }

// Over photographs of brick, board and render, so greyer than they look here.
const Vec3 kBrick[7] = { { .36f, .26f, .24f }, { .48f, .58f, .56f }, { .50f, .66f, .66f }, { .27f, .22f, .22f }, { .42f, .36f, .30f },
    { .38f, .46f, .42f }, { .54f, .50f, .44f } };
const Vec3 kBoards[9] = { { .64f, .62f, .57f }, { .43f, .50f, .53f }, { .58f, .52f, .36f }, { .36f, .45f, .37f }, { .53f, .37f, .31f },
    { .60f, .57f, .62f },
                          { .62f, .58f, .44f }, { .33f, .39f, .47f }, { .66f, .60f, .55f } };

NyBox makeBox(const Vec3& c, const Vec3& h, const Vec3& tint, S skin, bool solid = true, bool roof = false) {
    NyBox b;
    b.center = c; b.half = h; b.tint = tint; b.skin = skin; b.solid = solid; b.roof = roof;
    return b;
}
void lawn(NyBlock& b, float x0, float z0, float x1, float z1, S skin = S::Grass) {
    b.boxes.push_back(makeBox(Vec3(.5f * (x0 + x1), .014f, .5f * (z0 + z1)), Vec3(.5f * (x1 - x0), .004f, .5f * (z1 - z0)), Vec3(1, 1, 1), skin,
        false));
}

// Is there a street here? Asked of the points just outside a block.
bool street(float x, float z) {
    for (int k = 0; k < kRows; ++k) {
        if (std::fabs(z - kZ[k]) > kerbZ(k)) continue;
        for (int i = 0; i + 1 < kCols; ++i) if (x > kX[i] && x < kX[i + 1] && roadE(i, k)) return true;
    }
    for (int i = 0; i < kCols; ++i) {
        if (std::fabs(x - kX[i]) > kerbX(i)) continue;
        if (i == 0 && z > kings::kStreetZ[0] && z < kZ[0]) return true;
        for (int k = 0; k + 1 < kRows; ++k) if (z > kZ[k] && z < kZ[k + 1] && roadN(i, k)) return true;
    }
    return false;
}

struct Builder {
    Town& town;

    // ---- houses ----------------------------------------------------------------
    struct Kind { float lo, hi, deep, front; };
    static Kind of(Home h) {
        switch (h) {
        case Home::Terrace:  return { 5.9f, 6.7f, 12.6f, 3.4f };
        case Home::Detached: return { 11.6f, 13.6f, 11.0f, 5.2f };
        case Home::Flats:    return { 30.0f, 42.0f, 18.4f, 3.6f };
        case Home::Shops:    return { 6.4f, 10.6f, 18.0f, 0.0f };
        default:             return { 19.0f, 34.0f, 25.0f, 0.0f };
        }
    }
    void house(NyBlock& b, Home kind, float s0, float s1, float line, const Vec3& out, bool corner, uint32_t& rng) {
        const bool ew = out.x != 0.0f;
        const Kind K = of(kind);
        float drive = 0.0f;
        House h{};
        h.kind = kind; h.out = out; h.front = K.front; h.corner = corner;
        if (kind == Home::Detached) {
            // A driveway up one side, a way round to the back on the other.
            drive = 3.0f;
            const bool plus = ew ? out.x > 0 : out.z < 0;              // the house's left hand, as it looks at the street
            (plus ? s1 : s0) -= plus ? drive : -drive;
            (plus ? s0 : s1) += plus ? 0.75f : -0.75f;
            h.drive = drive;
        }
        const float sign = ew ? out.x : out.z, f = line - sign * K.front, r = f - sign * (kind == Home::Shed ? K.deep : K.deep + pick(rng, -.5f,
            .5f));
        const float lo = std::min(f, r), hi = std::max(f, r);
        h.at = ew ? NyRect{ lo, s0, hi, s1 } : NyRect{ s0, lo, s1, hi };
        S skin = S::Brick;
        CityFacade::Kind art = CityFacade::Brownstone;
        float ground = 0.0f;
        bool upper = true;
        int faces = corner ? 15 : 3;
        switch (kind) {
        case Home::Terrace:  h.high = rnd(rng) < .78f ? 7.4f : 10.1f; h.tint = kBrick[dice(rng, 7)]; break;
        case Home::Detached:
            h.high = rnd(rng) < .8f ? 6.0f : 3.6f; h.tint = kBoards[dice(rng, 9)];
            skin = rnd(rng) < .66f ? S::Wood : rnd(rng) < .5f ? S::Plaster : S::Brick;
            if (skin == S::Brick) h.tint = kBrick[dice(rng, 7)];
            if (skin == S::Wood) skin = nySiding(Vec3(h.at.x0 + h.at.x1, 0, h.at.z0 + h.at.z1));
            faces = 15;
            break;
        case Home::Flats:    h.high = 14.0f + 3.46f * (float)dice(rng, 3); h.tint = kBrick[dice(rng, 7)]; art = CityFacade::Campus; upper = false;
        faces = 15; break;
        case Home::Shops:    ground = 4.0f; h.high = ground + 2.85f * (float)(1 + dice(rng, 3)); h.tint = kBrick[dice(rng, 7)]; break;
        case Home::Shed:     h.high = 7.2f + 3.6f * (float)dice(rng, 3); h.tint = kBrick[dice(rng, 7)] * .92f; art = CityFacade::Campus;
        upper = false; faces = 15; break;
        }
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), .5f * h.high, .5f * (h.at.z0 + h.at.z1)), half(.5f * (h.at.x1 - h.at.x0), .5f * h.high,
            .5f * (h.at.z1 - h.at.z0));
        b.boxes.push_back(makeBox(c, half, h.tint, skin, true, true));
        CityFacade F{ c + Vec3(0, .5f * ground, 0), half - Vec3(0, .5f * ground, 0), out, kind == Home::Flats || kind == Home::Shed ? 3 * dice(rng,
            20) : 2 * dice(rng, 30), true, art };
        F.faces = (unsigned char)faces;
        F.upper = upper;
        b.facades.push_back(F);
        b.top = std::max(b.top, h.high + 1.0f);
        h.look = dice(rng, 10000);
        const Vec3 side = ew ? Vec3(0, 0, 1) : Vec3(1, 0, 0), aside(std::fabs(out.x), 0, std::fabs(out.z));
        const float w = ew ? half.z : half.x, d = ew ? half.x : half.z;
        if (kind != Home::Detached) {
            // A parapet: along the street only on a row, all round on a block that stands free.
            const float high = kind == Home::Terrace ? .32f : .46f;
            b.boxes.push_back(makeBox(c + out * (d - .12f) + Vec3(0, half.y + high, 0), side * w + aside * .16f + Vec3(0, high, 0), h.tint, S::Brick,
                false));
            if (kind == Home::Flats || kind == Home::Shed) {
                b.boxes.push_back(makeBox(c - out * (d - .12f) + Vec3(0, half.y + high, 0), side * w + aside * .16f + Vec3(0, high, 0), h.tint,
                    S::Brick, false));
                for (float q : { -1.0f, 1.0f }) b.boxes.push_back(makeBox(c + side * (q * (w - .12f)) + Vec3(0, half.y + high, 0),
                    side * .16f + aside * d + Vec3(0, high, 0), h.tint, S::Brick, false));
                b.boxes.push_back(makeBox(c + side * (w * pick(rng, -.4f, .4f)) + Vec3(0, half.y + 1.4f, 0), Vec3(2.2f, 1.4f, 2.5f), h.tint * .8f,
                    S::Brick, true, true));
            }
            if (kind == Home::Shops)
                b.boxes.push_back(makeBox(c + out * (d + .13f) + Vec3(0, half.y - .28f, 0), side * w + aside * .24f + Vec3(0, .2f, 0),
                    Vec3(.24f, .23f, .21f), S::Metal, false));
        }
        town.houses.push_back(h);
    }
    // Houses side by side from s0 to s1 with their fronts on `line`, stepping over any
    // lot that Queens.h gives to a building of its own.
    void row(NyBlock& b, float s0, float s1, float line, const Vec3& out, Home kind, uint32_t& rng) {
        const Kind K = of(kind);
        const bool ew = out.x != 0.0f;
        const float back = line - (ew ? out.x : out.z) * (K.front + K.deep + .6f);
        struct Gap { float a, b; };
        std::vector<Gap> gaps;
        for (int i = 0; i < (int)Site::Count; ++i) {
            const NyRect r = site((Site)i).at, mine = ew ? NyRect{ std::min(line, back), s0, std::max(line, back), s1 }
                : NyRect{ s0, std::min(line, back), s1, std::max(line, back) };
            if (r.x0 < mine.x1 && mine.x0 < r.x1 && r.z0 < mine.z1 && mine.z0 < r.z1) gaps.push_back(ew ? Gap{ r.z0, r.z1 } : Gap{ r.x0, r.x1 });
        }
        std::sort(gaps.begin(), gaps.end(), [](const Gap& p, const Gap& q) { return p.a < q.a; });
        gaps.push_back({ s1, s1 });
        float s = s0;
        for (const Gap& g : gaps) {
            const float end = std::min(g.a, s1);
            // Terraces come in groups of a builder's six or eight, with a way through between.
            for (int n = 0; end - s > K.lo * .82f; ++n) {
                float w = pick(rng, K.lo, K.hi);
                if (end - s - w < K.lo * .82f) w = end - s;
                if (w > K.hi * 1.2f && w > K.lo * 1.7f) w *= .5f;       // what is left over is shared by two
                const bool last = s + w >= end - .01f, lane = kind == Home::Terrace && n % 8 == 7 && !last;
                const float cut = kind == Home::Flats ? 1.6f : 0.0f;
                house(b, kind, s + cut, s + w - cut, line, out, s <= s0 + .01f || last || n % 8 == 0 || lane, rng);
                s += w + (lane ? 1.7f : 0.0f);
            }
            s = std::max(s, g.b);
        }
    }

    // ---- kerbs -----------------------------------------------------------------
    void kerbs(NyBlock& b, uint32_t& rng) {
        struct Side { Vec3 from, along, in; float len; };
        const Side sides[4] = { { Vec3(b.px0, 0, b.pz0), kEast, kNorth, b.px1 - b.px0 }, { Vec3(b.px0, 0, b.pz1), kEast, kSouth, b.px1 - b.px0 },
                                { Vec3(b.px0, 0, b.pz0), kNorth, kEast, b.pz1 - b.pz0 }, { Vec3(b.px1, 0, b.pz0), kNorth, kWest, b.pz1 - b.pz0 } };
        for (const Side& s : sides) {
            if (s.len < 30.0f) continue;
            const Vec3 mid = s.from + s.along * (.5f * s.len) - s.in * 2.5f;
            const bool meridian = std::fabs(mid.z - kElZ) < 7.5f && s.in.z != 0.0f;
            const bool wide = meridian || [&] {
                for (int i = 0; i < kCols; ++i) if (s.in.x != 0.0f && wideX(i) && std::fabs(mid.x - kX[i]) < 8.0f) return true;
                for (int k = 0; k < kRows; ++k) if (s.in.z != 0.0f && wideZ(k) && std::fabs(mid.z - kZ[k]) < 8.0f) return true;
                return false;
            }();
            const bool works = b.zone == Z::Warehouse || b.zone == Z::Quay || b.zone == Z::Landmark;
            auto on = [&](float d) { const Vec3 p = s.from + s.along * d - s.in * 2.5f; return street(p.x, p.z); };
            auto spot = [&](float d, float in) { return s.from + s.along * d + s.in * in; };
            // Clear of the bridge's deck and of the viaduct's piers.
            auto open = [&](const Vec3& p) {
                return (std::fabs(p.z - kBridgeZ) > 13.0f || p.x > kBridgeDown + 6.0f) && std::fabs(p.z - kHighZ) > 9.0f; };
            const bool tall = wide && !meridian;                       // short ones fit under the railway
            const float every = tall ? 27.0f : 30.0f;
            for (float d = 11.0f; d < s.len - 9.0f; d += every) {
                const Vec3 p = spot(d, .55f);
                if (on(d) && open(p)) b.lamps.push_back({ Vec3(p.x, tall ? 6.8f : 4.2f, p.z), Vec3(1.0f, .78f, .52f), tall ? 390.0f : 215.0f,
                    tall ? 25.0f : 19.0f, 66, 26 });
            }
            if (!works && !meridian)
                for (float d = 16.0f; d < s.len - 12.0f; d += pick(rng, 8.5f, 13.0f)) {
                    const Vec3 p = spot(d, .95f);
                    if (std::fabs(std::remainder(d - 11.0f, every)) < 2.2f || !on(d) || !open(p)) continue;
                    b.trees.push_back({ p, pick(rng, 7.5f, 11.5f), pick(rng, 2.1f, 3.1f), dice(rng, 1000) });
                }
            auto put = [&](FixtureKind k, float d, float in, const Vec3& out) { if (on(d) && open(spot(d, in))) b.fixtures.push_back({ k,
                spot(d, in), out, 0 }); };
            put(FixtureKind::Hydrant, 7.0f, .6f, -s.in);
            if (wide) put(FixtureKind::Bin, 5.0f, .75f, -s.in);
            if (meridian) {
                put(FixtureKind::Bin, s.len - 5.0f, .75f, -s.in);
                if (rnd(rng) < .6f) put(FixtureKind::Mailbox, s.len - 9.0f, .8f, -s.in);
            }
        }
    }

    // ---- blocks ----------------------------------------------------------------
    static NyBlock square(int i, int k, int i1, int k1) {
        NyBlock b{};
        b.x0 = kX[i] + lineX(i);  b.px0 = kX[i] + kerbX(i);
        b.x1 = kX[i1] - lineX(i1); b.px1 = kX[i1] - kerbX(i1);
        b.z0 = kZ[k] + lineZ(k);  b.pz0 = kZ[k] + kerbZ(k);
        b.z1 = kZ[k1] - lineZ(k1); b.pz1 = kZ[k1] - kerbZ(k1);
        return b;
    }
    void add(NyBlock&& b, uint32_t& rng) {
        kerbs(b, rng);
        if (b.top < 4.0f) b.top = 12.0f;
        town.blocks.push_back(std::move(b));
    }
    static uint32_t seedOf(uint32_t seed, int a, int b) {
        uint32_t r = seed ^ (uint32_t)((a + 13) * 73856093) ^ (uint32_t)((b + 7) * 19349663);
        r |= 1u;
        for (int w = 0; w < 4; ++w) rnd(r);
        return r;
    }

    // New glass by the river, either side of the old high bridge: what the borough shows midtown.
    void towers(uint32_t seed) {
        struct Tower { float x, z, hx, hz, base, top; };
        static const Tower all[] = { { 2014, 1456, 17, 14, 14, 112 }, { 2064, 1457, 15, 13, 14, 88 }, { 2116, 1455, 19, 14, 17, 134 },
                                     { 2016, 1541, 18, 14, 17, 146 }, { 2068, 1542, 16, 13, 14, 96 }, { 2118, 1542, 17, 13, 14, 118 } };
        static const Vec3 glass[3] = { { .20f, .25f, .30f }, { .30f, .33f, .35f }, { .27f, .30f, .28f } };
        uint32_t rng = seedOf(seed, 71, 5);
        NyBlock b = square(0, 5, 1, 6);
        b.zone = Z::Tower;
        for (const Tower& t : all) {
            const Vec3 out = t.z < kHighZ ? kSouth : kNorth, tint = glass[dice(rng, 3)];
            auto tier = [&](float y0, float y1, float k, S skin, const Vec3& col) {
                const Vec3 c(t.x, .5f * (y0 + y1), t.z), h(t.hx * k, .5f * (y1 - y0), t.hz * k);
                b.boxes.push_back(makeBox(c, h, col, skin, true, true));
                CityFacade F{ c, h, out, dice(rng, 60), y0 == 0.0f, CityFacade::Tower };
                F.upper = y0 > 0.0f;
                b.facades.push_back(F);
            };
            tier(0, t.base, 1.0f, S::Stone, Vec3(.52f, .50f, .46f));
            tier(t.base, t.top, .86f, S::Metal, tint);
            tier(t.top, t.top + 6.8f, .55f, S::Metal, tint * .8f);
            b.top = std::max(b.top, t.top + 8.0f);
        }
        add(std::move(b), rng);
    }
    void living(int i, int k, uint32_t& rng) {
        NyBlock b = square(i, k, i + 1, k + 1);
        Home s = Home::Terrace, n = Home::Terrace;
        switch (k) {
        case 0: case 1: s = n = i < 2 ? Home::Shed : Home::Terrace; break;
        case 2: s = n = Home::Flats; break;
        case 3: s = Home::Flats; n = Home::Shops; break;
        case 4: s = Home::Shops; n = Home::Terrace; break;
        case 5: s = n = Home::Terrace; break;
        default: s = n = i < 3 ? Home::Terrace : Home::Detached; break;
        }
        b.zone = s == Home::Shed ? Z::Warehouse : k == 2 ? Z::Flats : k == 3 || k == 4 ? Z::Shops : s == Home::Detached ? Z::Frame : Z::Brownstone;
        // The yards behind. The strip under the viaduct is QueensHigh's: its ground is laid apart.
        const float d0 = of(s).front + of(s).deep + 1.0f, d1 = of(n).front + of(n).deep + 1.0f, y0 = b.z0 + d0, y1 = b.z1 - d1;
        if (k == 5) {
            lawn(b, b.x0 + .5f, y0, b.x1 - .5f, 1484.0f);
            lawn(b, b.x0 + .5f, 1516.0f, b.x1 - .5f, y1);
        } else if (y1 - y0 > 10.5f && s != Home::Shed && s != Home::Shops && n != Home::Shops)
            lawn(b, b.x0 + .5f, y0, b.x1 - .5f, y1);
        row(b, b.x0, b.x1, b.z0, kSouth, s, rng);
        row(b, b.x0, b.x1, b.z1, kNorth, n, rng);
        add(std::move(b), rng);
    }
    // A named place: its pavement, and whatever is laid over it.
    NyBlock ground(const NyRect& r, float px0, float pz0, float px1, float pz1, Z zone) {
        NyBlock b{};
        b.x0 = r.x0; b.z0 = r.z0; b.x1 = r.x1; b.z1 = r.z1;
        b.px0 = px0; b.pz0 = pz0; b.px1 = px1; b.pz1 = pz1;
        b.zone = zone;
        return b;
    }

    void places(uint32_t seed) {
        uint32_t rng = seedOf(seed, 41, 3);
        // In lengths a camera can lose behind it.
        for (int i = 0; i < 4; ++i) {
            const float a = i ? 2000.0f + 400.0f * (float)i : kYard.x0, e = 2400.0f + 400.0f * (float)i;
            NyBlock b = ground({ a, kYard.z0, e, kYard.z1 }, i ? a : kX[0] + kerbX(0), kYard.z0, e, kZ[0] - kerbZ(0), Z::Quay);
            lawn(b, a, kYard.z0 + .5f, e, kYard.z1, S::Asphalt);
            add(std::move(b), rng);
        }
        const float bank[6] = { kGantry.z0, 1165.0f, 1330.0f, 1570.0f, 1750.0f, kGantry.z1 };
        for (int i = 0; i < 5; ++i) {
            NyBlock b = ground({ kBankX, bank[i], kGantry.x1, bank[i + 1] }, kBankX, bank[i], i < 4 ? kX[0] - kerbX(0) : kGantry.x1, bank[i + 1],
                Z::Quay);
            // Lawns, but not under the bridge.
            if (i == 1) { lawn(b, 1917, 1177, 1960, 1222); lawn(b, 1917, 1258, 1960, 1318); }
            else lawn(b, 1917, bank[i] + (i ? 12.0f : 58.0f), 1960, bank[i + 1] - 12.0f);
            add(std::move(b), rng);
        }
        {
            NyBlock b = square(0, 2, 1, 4);
            b.zone = Z::Fair;
            add(std::move(b), rng);
            NyBlock g = square(1, 2, 2, 4);
            g.zone = Z::Park;
            lawn(g, 2168, 1186, 2300, 1222);
            lawn(g, 2168, 1258, 2300, 1309);
            add(std::move(g), rng);
        }
        for (int i : { 2, 3 }) {
            NyBlock b = square(i, 0, i + 1, 1);
            b.zone = Z::Warehouse;
            lawn(b, b.x0, b.z0, b.x1, b.z1, S::Asphalt);
            add(std::move(b), rng);
        }
        {
            NyBlock b = square(4, 0, 6, 2);
            b.zone = Z::Park;
            lawn(b, b.x0 + .4f, b.z0 + .4f, b.x1 - .4f, b.z1 - .4f);
            add(std::move(b), rng);
            // The park, in four pieces round the lake.
            const float cut[4] = { 0, 3170.0f, 3340.0f, 0 };
            for (int i = 0; i < 3; ++i) {
                NyBlock q = square(6, 0, 9, 4);
                if (i > 0) q.x0 = q.px0 = cut[i];
                if (i < 2) q.x1 = q.px1 = cut[i + 1];
                q.zone = Z::Park;
                const float x0 = i ? q.x0 : q.x0 + .4f, x1 = i < 2 ? q.x1 : q.x1 - .4f, z0 = q.z0 + .4f, z1 = q.z1 - .4f;
                const float l0 = std::max(x0, kLake.x0), l1 = std::min(x1, kLake.x1);
                if (l0 >= l1) lawn(q, x0, z0, x1, z1);
                else {
                    lawn(q, x0, z0, x1, kLake.z0);
                    lawn(q, x0, kLake.z1, x1, z1);
                    if (l0 > x0) lawn(q, x0, kLake.z0, l0, kLake.z1);
                    if (l1 < x1) lawn(q, l1, kLake.z0, x1, kLake.z1);
                }
                add(std::move(q), rng);
            }
            NyBlock s = square(0, 6, 2, 8);
            s.zone = Z::Landmark;
            add(std::move(s), rng);
        }
        for (int i = 0; i < 3; ++i) {
            const float a = kAirfield.x0 + 370.0f * (float)i, e = a + 370.0f;
            NyBlock b = ground({ a, kAirfield.z0, e, kAirfield.z1 }, a, kZ[8] + kerbZ(8), e, kAirfield.z1, Z::Landmark);
            lawn(b, a, 1872.0f, e, kAirfield.z1 - .5f);
            add(std::move(b), rng);
        }
        {
            NyBlock b = ground(kTanks, kGantry.x1, 1790.5f, kAirfield.x0, kTanks.z1, Z::Quay);
            lawn(b, kTanks.x0, kTanks.z0, kTanks.x1, kTanks.z1, S::Asphalt);
            add(std::move(b), rng);
        }
    }
    // What closes the view past the last streets.
    void edges(uint32_t seed) {
        uint32_t rng = seedOf(seed, 53, 9);
        for (int i = 0; i < 3; ++i) {
            NyBlock b{};
            b.x0 = b.px0 = i ? kX[i] : kGantry.x1; b.x1 = b.px1 = i < 2 ? kX[i + 1] : kAirfield.x0 - 10.0f;
            b.z0 = kZ[8] + lineZ(8); b.pz0 = kZ[8] + kerbZ(8); b.z1 = b.pz1 = 1790.5f;
            b.zone = Z::Warehouse;
            row(b, b.x0, b.x1, b.z0, kSouth, Home::Shed, rng);
            add(std::move(b), rng);
        }
        for (int k = 0; k + 1 < kRows; ++k) {
            NyBlock b{};
            b.x0 = kX[9] + lineX(9); b.px0 = kX[9] + kerbX(9); b.x1 = b.px1 = b.x0 + 24.0f;
            b.z0 = b.pz0 = kZ[k]; b.z1 = b.pz1 = kZ[k + 1];
            b.zone = Z::Brownstone;
            // The viaduct goes through here.
            if (k == 5) { row(b, b.z0, kHighZ - 9.0f, b.x0, kWest, Home::Terrace, rng); row(b, kHighZ + 9.0f, b.z1, b.x0, kWest, Home::Terrace,
                rng); }
            else row(b, b.z0, b.z1, b.x0, kWest, k == 3 || k == 4 ? Home::Shops : Home::Terrace, rng);
            add(std::move(b), rng);
            NyBlock f{};
            f.x0 = f.px0 = 3556.0f; f.x1 = f.px1 = 3584.0f; f.z0 = f.pz0 = kZ[k]; f.z1 = f.pz1 = kZ[k + 1];
            f.zone = Z::Flats;
            if (k == 5) { row(f, f.z0, kHighZ - 9.0f, f.x0, kWest, Home::Flats, rng); row(f, kHighZ + 9.0f, f.z1, f.x0, kWest, Home::Flats, rng); }
            else row(f, f.z0, f.z1, f.x0, kWest, Home::Flats, rng);
            f.top = std::max(f.top, 12.0f);
            town.blocks.push_back(std::move(f));
        }
    }
};
} // namespace

Lot site(Site s) {
    static const Lot all[(int)Site::Count] = {
        { { 2331.4f, 1295, 2360, 1318 }, kNorth },              // the diner, on the avenue's corner
        { { 2560, 1342, 2571, 1361 }, kSouth },                 // the bakery
        { { 2400, 1342, 2411, 1361 }, kSouth },                 // the laundry
        { { 2900, 1299, 2912, 1318 }, kNorth },                 // the spice shop
        { { 3080, 1342, 3094, 1361 }, kSouth },                 // the dumpling house, across from the park
        { { 2499, 1581.4f, 2545, 1651 }, kWest },               // the church
        { { 2839, 1581.4f, 2888, 1651 }, kWest },               // the temple
        { { 3011.4f, 1581.4f, 3060, 1651 }, kWest },            // the mosque
        { { 2900, 1669, 2914, 1696 }, kSouth } };               // a house with its door open
    return all[(int)s];
}

Town plan(uint32_t seed) {
    Town t;
    Builder b{ t };
    for (int k = 0; k + 1 < kRows; ++k)
        for (int i = 0; i + 1 < kCols; ++i) {
            if (k == 0 && (i == 2 || i == 3)) continue;                  // the repair shops
            if (k < 2 && (i == 4 || i == 5)) continue;                   // the graves
            if (k < 4 && i >= 6) continue;                               // the park
            if ((k == 2 || k == 3) && i < 2) continue;                   // the market, the green
            if (k >= 6 && i < 2) continue;                               // the studios
            if (k == 5 && i == 0) continue;                              // the towers
            uint32_t rng = Builder::seedOf(seed, i, k);
            b.living(i, k, rng);
        }
    b.towers(seed);
    b.places(seed);
    b.edges(seed);
    return t;
}
}} // namespace pm::queens
