// QueensHomes.cpp - eleven hundred and fifty homes: the plan's houses told apart, row
// by row, and each handed to whoever dresses that kind. What belongs to a row and not
// to a house is made here: gates in the ways through, fences at the ends of the yards.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart {
namespace qhomes {
namespace {
constexpr float kDriveEnd = 10.35f;                       // where the drive stops, from the front wall
struct Row { size_t first, last; float limit; Behind behind; const NyBlock* in; };

float edge(const House& h, bool high) {                   // along the street; a detached house's lot is wider than its walls
    const float w = h.out.x != 0 ? (high ? h.at.z1 : h.at.z0) : high ? h.at.x1 : h.at.x0;
    if (h.kind != Home::Detached) return w;
    const bool plus = h.out.x != 0 ? h.out.x > 0 : h.out.z < 0;           // the drive's end of it
    return w + (high ? (plus ? h.drive : .75f) : -(plus ? .75f : h.drive));
}
float backOf(const House& h) { return h.out.x > 0 ? h.at.x0 : h.out.x < 0 ? h.at.x1 : h.out.z > 0 ? h.at.z0 : h.at.z1; }

// Where the yards of a row end, and at what.
void behind(const Town& town, Row& r) {
    const House& h = town.houses[r.first];
    const float s = h.out.x + h.out.z, back = backOf(h);
    r.behind = Behind::Yard;
    if (h.out.x != 0) { r.limit = back - s * 9.0f; return; }
    // the stone viaduct's ground
    if (r.in->z0 < 1484.0f && r.in->z1 > 1516.0f) { r.behind = Behind::Strip; r.limit = s < 0 ? 1483.4f : 1516.6f; return; }
    const float mid = .5f * (r.in->z0 + r.in->z1);
    bool shops = false;
    for (const House& o : town.houses) shops = shops || (o.kind == Home::Shops && o.out.z == -h.out.z && o.at.z0 > r.in->z0 - 1 && o.at.z1 < r.in->z1 + 1 && o.at.x0 > r.in->x0 - 1 && o.at.x1 < r.in->x1 + 1);
    if (shops) { r.behind = Behind::Strip; r.limit = back - s * (h.kind == Home::Flats ? 14.0f : 17.0f); return; }
    r.limit = mid;
    if (h.kind == Home::Terrace && std::fabs(mid - back) > 14.5f) { r.behind = Behind::Lane; r.limit = mid + s * 2.6f; }
}

std::vector<Row> rowsOf(const Town& town) {
    std::vector<Row> rows;
    const std::vector<House>& all = town.houses;
    for (size_t i = 0; i < all.size(); ++i) {
        const House& h = all[i];
        if (h.kind == Home::Shops || h.kind == Home::Shed) continue;
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1));
        const NyBlock* in = nullptr;
        for (const NyBlock& b : town.blocks) if (c.x > b.x0 && c.x < b.x1 && c.z > b.z0 && c.z < b.z1) { in = &b; break; }
        if (!in) continue;
        if (!rows.empty() && rows.back().last + 1 == i && rows.back().in == in) {
            const House& o = all[i - 1];
            if (o.kind == h.kind && dot(o.out, h.out) > .5f && edge(h, false) - edge(o, true) < 4.0f && edge(h, false) > edge(o, true) - .1f) {
                rows.back().last = i; continue; }
        }
        rows.push_back({ i, i, 0, Behind::Yard, in });
    }
    for (Row& r : rows) behind(town, r);
    return rows;
}

void fillPlot(Plot& p, const Row& r) {
    const House& h = p.h;
    const queenspart::Front q(h);
    p.f = Frame::facing(q.at, h.out);
    p.half = q.half; p.deep = q.deep; p.front = h.front;
    p.room = std::fabs(r.limit - backOf(h));
    p.behind = r.behind;
    p.next = h.out.x != 0 ? (p.f.x.z > 0 ? 1.0f : -1.0f) : p.f.x.x > 0 ? 1.0f : -1.0f;
    p.rng = seedAt(q.at.x, q.at.z, 7);
    for (const CityFacade& f : r.in->facades) {
        if (std::fabs(f.center.x - .5f * (h.at.x0 + h.at.x1)) > .02f || std::fabs(f.center.z - .5f * (h.at.z0 + h.at.z1)) > .02f) continue;
        const nyhouse::Tier t{ f.center - f.half, f.center + f.half, h.tint, S::Brick, f };
        for (int k = 0; k < 4; ++k) p.pane[k] = nyhouse::baysOf(t, k);
        for (const NyBox& b : r.in->boxes) if (b.solid && std::fabs(b.center.x - f.center.x) < .01f && std::fabs(b.center.z - f.center.z) < .01f) {
            p.wall = b.skin; break; }
        break;
    }
    auto clear = [&](const Vec3& q0) { const Vec3 d = q0 - p.f.o; const float u = dot(d, p.f.x), v = dot(d, p.f.z);
        if (std::fabs(u) < 1.9f && v > 0 && v < p.front + 4.4f) p.open = false; };
    for (const NyTree& t : r.in->trees) clear(t.pos);
    for (const CityLamp& l : r.in->lamps) clear(l.pos);
    for (const CityFixture& f : r.in->fixtures) clear(f.base);
}

// A wall across the end of the yards, seen from the side street: brick below, boards or ivy over it.
void closing(const Row& r, const House& h, bool high, Layers& L, Runs& runs, NyDetail& out) {
    if (h.kind == Home::Flats) return;
    const float e = edge(h, high) + (high ? -.06f : .06f), s = h.out.x + h.out.z;
    const float from = h.kind == Home::Detached ? (h.out.x != 0 ? (h.out.x > 0 ? h.at.x1 : h.at.x0) : h.out.z > 0 ? h.at.z1 : h.at.z0) - s * kDriveEnd : backOf(h) + s * .3f;
    auto at = [&](float t) { return h.out.x != 0 ? Vec3(t, 0, e) : Vec3(e, 0, t); };
    const Vec3 a = at(from), b = at(r.limit), d = normalizeSafe(b - a, Vec3(0, 0, 1)), n = h.out.x != 0 ? Vec3(0, 0,
        high ? 1.0f : -1.0f) : Vec3(high ? 1.0f : -1.0f, 0, 0);
    const float len = length(b - a);
    runs.add(a, b, 2.0f, .10f);
    NyPart& p = L.body.at((a + b) * .5f);
    const Frame f{ (a + b) * .5f, d, n };
    Kit k(p, out, f);
    k.box(k[S::Brick], 0, .35f, 0, .5f * len, .35f, .10f, lerp(h.tint, kBrickRed, .5f), Front | Back | Top);
    const int m = std::max(1, (int)std::lround(len / 2.6f));
    for (int i = 0; i < m; ++i) {
        const float c = len * (((float)i + .5f) / (float)m - .5f), w = .5f * len / (float)m;
        const float shade = .85f + .07f * (float)((i * 5 + h.look) % 4);
        k.box(k[S::Softwood], c, 1.35f, 0, w, .65f + .04f * (float)(i % 2), .03f, (h.look & 1 ? kPine : kVinyl) * shade, Front | Back | Top);
        // honeysuckle coming over the top
        if ((h.look + i) % 5 == 0) k.ball(k[S::Grass], c, 1.75f, 0, .8f * w, .45f, .34f, kLeafy * shade, 3, 7);
    }
}
} // namespace
} // namespace qhomes

void homes(const Here& here, NyDetail& out) {
    using namespace qhomes;
    Layers L;
    Runs runs;
    const std::vector<House>& all = here.town.houses;
    for (const Row& r : rowsOf(here.town)) {
        // Within a row a builder's group runs until the way through to the back.
        for (size_t i = r.first; i <= r.last; ) {
            size_t e = i;
            while (e < r.last && (all[i].kind != Home::Terrace || edge(all[e + 1], false) - edge(all[e], true) < .3f)) ++e;
            for (size_t k = i; k <= e; ++k) {
                Plot p{ all[k], out, L, runs, Frame{} };
                fillPlot(p, r);
                p.nth = (int)(k - i); p.count = (int)(e - i) + 1;
                p.group = seedAt(all[i].at.x0, all[i].at.z0, 31) >> 4;
                if (p.pane[0].cols == 0) continue;
                if (p.h.kind == Home::Terrace) { terrace(p); terraceYard(p); }
                else if (p.h.kind == Home::Detached) detached(p);
                else flats(p);
                if (k == e && e < r.last && p.h.kind == Home::Terrace) {   // the way through, and the iron gate that keeps it theirs
                    const float w = edge(all[e + 1], false) - edge(all[e], true), x0 = p.next * p.half, x1 = p.next * (p.half + w);
                    Kit b = p.body(), f = p.fine();
                    fence(b, f, std::min(x0, x1), std::max(x0, x1), -.8f, Fence::Iron, kBrickRed);
                    for (float y : { 1.4f, 1.9f }) b.box(b[S::Ironwork], .5f * (x0 + x1), y, -.8f, .5f * w, .02f, .02f, kIron, kSides3);
                    for (int j = 0; j < 7; ++j) slat(b, b[S::Ironwork], lerpf(x0, x1, ((float)j + .5f) / 7), .95f, 2.05f, -.8f, .014f, kIron);
                    b.flat(b[S::Stone], std::min(x0, x1), -p.deep, std::max(x0, x1), p.front, .034f, kDrive * .8f);
                    trashCan(f, .5f * (x0 + x1), -1.6f);
                    p.fenceSolid(x0, -.8f, x1, -.8f, 2.05f);
                }
            }
            i = e + 1;
        }
        closing(r, all[r.first], false, L, runs, out);
        closing(r, all[r.last], true, L, runs, out);
    }
    openHouse(here, L, runs, out);
    kerbLife(here, L, out);
    L.into(out);
    runs.into(out);
    beyond(out);
}
}} // namespace pm::queenspart
