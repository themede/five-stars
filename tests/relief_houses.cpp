// relief_houses - the houses of a hill: level on their lots, shut down to the pavement all round,
// doors where the pavement is, nothing floating or sunk, rooms in one piece and open to the street.
//   relief_houses          every check
//   relief_houses list     every lot that leaves its pavement by over .45 m
#include "ny_view.h"
#include "relief_walk.h"
#include "../src/world/LandHeight.h"
#include "../src/world/NewYorkRender.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace pm;

static int g_bad = 0, g_all = 0;
static void check(bool ok, const char* what, double got) {
    ++g_all;
    if (!ok) ++g_bad;
    std::printf("%s  %s: %.3f\n", ok ? "ok  " : "FAIL", what, got);
}
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
// Lines about single faults: the first few of a kind.
struct Few { int n = 0; bool more() { return ++n <= 12; } };

static bool inHill(const Vec3& p, float r = 0.0f) { return p.x > NyRelief::kX0 - r && p.x < NyRelief::kX1 + r && p.z > NyRelief::kZ0 - r && p.z < NyRelief::kZ1 + r; }
static float lowest(float x0, float z0, float x1, float z1) {
    float low = 1e9f;
    const int nx = 1 + (int)((x1 - x0) / 0.5f), nz = 1 + (int)((z1 - z0) / 0.5f);
    for (int i = 0; i <= nx; ++i) for (int k = 0; k <= nz; ++k) low = std::min(low, NyRelief::street(lerpf(x0, x1, (float)i / (float)nx), lerpf(z0, z1, (float)k / (float)nz)));
    return low;
}
static const char* what(const NewYork::Solid& s) {
    static char b[160];
    std::snprintf(b, sizeof b, "%.2f %.2f %.2f, half %.2f %.2f %.2f, surface %d", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z, (int)s.surface);
    return b;
}

int main(int argc, char** argv) {
    const bool list = argc > 1 && !std::strcmp(argv[1], "list");
    const double t0 = now();
    NyRelief::on(true);
    static RoadNet net;
    NewYork::layRoads(net);
    static NewYork city;
    city.build(net);
    static NyDetail d;
    buildNyParts(city, net, d);
    {   // The plan does not know of the hill: what asked for a real height on the way would be lifted twice.
        NyRelief::on(false);
        static RoadNet n2; NewYork::layRoads(n2);
        static NewYork c2; c2.build(n2);
        static NyDetail d2; buildNyParts(c2, n2, d2);
        size_t off = d.parts.size() != d2.parts.size();
        Vec3 at;
        for (size_t i = 0; i < d.parts.size() && !off; ++i) {
            auto same = [&](const SimpleMeshData& a, const SimpleMeshData& b) {
                if (a.verts.size() != b.verts.size()) { ++off; return; }
                for (size_t k = 0; k < a.verts.size(); ++k) if (std::fabs(a.verts[k].pos.y - b.verts[k].pos.y) > 1e-4f) { ++off; at = a.verts[k].pos; }
            };
            for (int s = 0; s < (int)NySkin::Count; ++s) same(d.parts[i].skin[s], d2.parts[i].skin[s]);
            same(d.parts[i].paint, d2.parts[i].paint); same(d.parts[i].glow, d2.parts[i].glow);
        }
        check(off == 0, "the plan is the same with the hill and without", (double)off);
        if (off) std::printf("      one at %.2f %.2f %.2f\n", at.x, at.y, at.z);
        NyRelief::on(true);
    }
    const double t1 = now();
    NyRelief::settle(city, d);
    std::printf("  the city in %.1f s, settled in %.3f s; %zu lots, %zu doors, %zu rooms, %zu places\n", t1 - t0, now() - t1, NyRelief::lots().size(), d.doors.size(), d.rooms.size(), d.places.size());
    const std::vector<NyRelief::Lot>& lots = NyRelief::lots();
    check(lots.size() > 50, "the hill has houses", (double)lots.size());

    // ---- the lots -----------------------------------------------------------
    {
        float gap = 0, above = 0;
        int torn = 0, bare = 0;
        Few few, few2;
        std::vector<float> ends;
        for (const NyRelief::Lot& l : lots) {
            const NyRect& r = l.at;
            float low = 1e9f;
            for (float t = 0; t <= 1.0f; t += 0.01f) low = std::min({ low, NyRelief::street(lerpf(r.x0, r.x1, t), r.z0), NyRelief::street(lerpf(r.x0, r.x1, t), r.z1), NyRelief::street(r.x0, lerpf(r.z0, r.z1, t)), NyRelief::street(r.x1, lerpf(r.z0, r.z1, t)) });
            gap = std::max(gap, l.low - low);
            above = std::max(above, l.low - l.y);
            // The pavement at both ends of the front, against the house's level.
            const Vec3 c(.5f * (r.x0 + r.x1), 0, .5f * (r.z0 + r.z1)), h(.5f * (r.x1 - r.x0), 0, .5f * (r.z1 - r.z0));
            const Vec3 front = c + Vec3(l.out.x * (h.x + .4f), 0, l.out.z * (h.z + .4f)), along = l.out.x != 0 ? Vec3(0, 0, h.z) : Vec3(h.x, 0, 0);
            const float a = NyRelief::street(front.x - along.x, front.z - along.z) - l.y, b = NyRelief::street(front.x + along.x, front.z + along.z) - l.y;
            const float most = std::max(std::fabs(a), std::fabs(b));
            if (NyRelief::raised(c, std::max(h.x, h.z))) ends.push_back(most);
            if (list && most > .45f) std::printf("    %.1f %.1f, %.1f x %.1f, front %.0f %.0f, level %.2f: the ends %+.2f %+.2f\n", c.x, c.z, 2 * h.x, 2 * h.z, l.out.x, l.out.z, l.y, a, b);
        }
        std::sort(ends.begin(), ends.end());
        auto share = [&](float q) { return ends.empty() ? 0.0f : ends[std::min(ends.size() - 1, (size_t)(q * (float)ends.size()))]; };
        int over45 = 0, over100 = 0;
        for (float e : ends) { over45 += e > .45f; over100 += e > 1.0f; }
        std::printf("  the ends of %zu raised fronts leave the pavement by: half %.2f, three quarters %.2f, nine in ten %.2f, most %.2f; over .45 m %d, over 1 m %d\n", ends.size(), share(.5f), share(.75f), share(.9f), share(1.0f), over45, over100);
        check(gap <= 0.02f, "no gap under a house: its foot over the lowest ground along it", gap);
        check(above <= 1e-4f, "a foot is never over the house's own level", above);
        check(share(1.0f) < 2.0f, "no front leaves its pavement by a storey", share(1.0f));

        // Two lots over one another at two levels: one house torn, and no single answer inside.
        float tear = 0;
        for (size_t i = 0; i < lots.size(); ++i) for (size_t k = i + 1; k < lots.size(); ++k) {
            const NyRect &a = lots[i].at, &b = lots[k].at;
            const float w = std::min(a.x1, b.x1) - std::max(a.x0, b.x0), q = std::min(a.z1, b.z1) - std::max(a.z0, b.z0), by = std::fabs(lots[i].y - lots[k].y);
            if (w < .3f || q < .3f || w * q < 1.0f || by < .05f) continue;
            ++torn; tear = std::max(tear, by);
            if (few.more()) std::printf("    lots %zu and %zu share %.1f x %.1f m at %.1f %.1f, levels %.2f and %.2f\n", i, k, w, q, std::max(a.x0, b.x0), std::max(a.z0, b.z0), lots[i].y, lots[k].y);
        }
        std::printf("  lots over one another differ by up to %.2f m\n", tear);
        check(torn == 0, "no house stands at two levels", torn);
        // A house of the layout that is nobody's lot would lean with the street.
        for (const NyBlock& b : city.blocks()) for (const NyBox& x : b.boxes) {
            if (x.fence || x.round || !x.solid || x.center.y - x.half.y > .3f || x.half.y < 1.5f || x.half.x < 1.5f || x.half.z < 1.5f) continue;
            if (!NyRelief::raised(x.center, 0.7f * std::max(x.half.x, x.half.z)) || NyRelief::lotAt(x.center.x, x.center.z)) continue;
            ++bare;
            if (few2.more()) std::printf("    a body without a lot at %.1f %.1f, %.1f x %.1f, %.1f high, zone %d\n", x.center.x, x.center.z, 2 * x.half.x, 2 * x.half.z, 2 * x.half.y, (int)b.zone);
        }
        check(bare == 0, "every house has its lot", bare);
    }

    // ---- the doors -----------------------------------------------------------
    {
        float worst = 0;
        int n = 0, lost = 0, shut = 0;
        Few few;
        for (const Vec3& p : d.doors) {
            if (!NyRelief::raised(p, 2.0f)) continue;
            ++n;
            const NyRelief::Lot* l = NyRelief::lotAt(p.x, p.z, .8f);
            if (!l) { ++lost; if (few.more()) std::printf("    no house at the door %.2f %.2f\n", p.x, p.z); continue; }
            const Vec3 side(l->out.z, 0, l->out.x);
            float off = 0;
            for (float o : { .1f, .4f, .8f }) for (float s : { -.5f, 0.0f, .5f }) { const Vec3 q = p + l->out * o + side * s; off = std::max(off, std::fabs(NyRelief::street(q.x, q.z) - l->y)); }
            worst = std::max(worst, off);
            if (off > .15f && few.more()) std::printf("    the door at %.2f %.2f is %.2f m off its pavement\n", p.x, p.z, off);
        }
        for (const NyShopLot& s : city.shopLots()) {
            const Vec3 c(.5f * (s.at.x0 + s.at.x1), 0, .5f * (s.at.z0 + s.at.z1));
            if (!NyRelief::raised(c, 10)) continue;
            const NyRelief::Lot* l = NyRelief::lotAt(c.x, c.z);
            if (!l || !l->door) { ++shut; if (few.more()) std::printf("    the shop at %.1f %.1f has %s\n", c.x, c.z, l ? "a level that asks no door" : "no lot"); }
        }
        std::printf("  %d shop doors on the hill\n", n);
        check(n > 0, "there are shop doors", n);
        check(worst <= .15f, "a door is at the pavement, metres off", worst);
        check(lost == 0, "every door is in a house", lost);
        check(shut == 0, "every shop stands at the level of its door", shut);
    }

    // ---- the solids -----------------------------------------------------------
    std::vector<NewYork::Solid> plan;
    city.solidsNear(Vec3(.5f * (NyRelief::kX0 + NyRelief::kX1), 0, .5f * (NyRelief::kZ0 + NyRelief::kZ1)), 380.0f, plan);
    for (const NewYork::Solid& s : d.solids) if (inHill(s.center, 60.0f)) plan.push_back(s);
    {
        size_t pieces = 0, raised = 0;
        int floats = 0, sunk = 0, open = 0, leans = 0, short_ = 0, moved = 0;
        float gapMost = 0, topMost = 0, stands = 0;
        Few f1, f2, f3, f4;
        std::vector<NewYork::Solid> out;
        int posts = 0; float postMost = 0, footMost = -1e9f;
        const double a = now();
        for (const NewYork::Solid& s : plan) {
            out.clear();
            NyRelief::lift(s, out);
            pieces += out.size();
            const Vec3 lo = s.center - s.half, hi = s.center + s.half;
            if (s.deck) { moved += out.size() != 1 || out[0].center.y != s.center.y; continue; }
            if (out.empty()) { ++short_; continue; }
            if (!NyRelief::raised(s.center, std::max(s.half.x, s.half.z)) || lo.y < -.6f) continue;
            ++raised;
            const bool grounded = lo.y < .3f, tall = s.half.y > 1.0f;
            const NyRelief::Lot* in = NyRelief::lotAt(s.center.x, s.center.z);
            float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f, area = 0;
            for (const NewYork::Solid& p : out) {
                x0 = std::min(x0, p.center.x - p.half.x); x1 = std::max(x1, p.center.x + p.half.x); z0 = std::min(z0, p.center.z - p.half.z); z1 = std::max(z1, p.center.z + p.half.z);
                area += 4 * p.half.x * p.half.z;
                const float bottom = p.center.y - p.half.y, top = p.center.y + p.half.y;
                if (!(p.half.y > 0.0f)) { ++sunk; if (f2.more()) std::printf("    turned over: %s\n", what(s)); continue; }
                if (in) {
                    // In a house: a wall goes down to the ground outside, and all keeps its height over the floor.
                    topMost = std::max(topMost, std::fabs(top - in->y - hi.y));
                    if (grounded && tall) {
                        const float gap = bottom - lowest(std::max(p.center.x - p.half.x, in->at.x0), std::max(p.center.z - p.half.z, in->at.z0), std::min(p.center.x + p.half.x, in->at.x1), std::min(p.center.z + p.half.z, in->at.z1));
                        gapMost = std::max(gapMost, gap);
                        if (gap > .1f) { ++open; if (f3.more()) std::printf("    a wall ends %.2f over the ground: %s\n", gap, what(s)); }
                    }
                    continue;
                }
                if (lo.y > 1.4f && NyRelief::lotAt(p.center.x, p.center.z, 2.2f)) continue;      // a sign: it hangs on the house
                // A post by a wall: its foot on the pavement, its head with the house, as its picture is drawn.
                if (hi.y > 1.4f && NyRelief::lotAt(s.center.x, s.center.z, 2.2f)) { ++posts; postMost = std::max(postMost, std::fabs(top - hi.y - NyRelief::datum(Vec3(p.center.x, hi.y, p.center.z)))); footMost = std::max(footMost, bottom - NyRelief::street(p.center.x, p.center.z)); continue; }
                // In the street: over its own piece of ground as high as it was over the flat one.
                const float g = NyRelief::street(p.center.x, p.center.z), up = top - g - hi.y;
                stands = std::max(stands, std::fabs(up));
                if (std::fabs(up) > .3f) { (up > 0 ? floats : sunk)++; if (f1.more()) std::printf("    %+.2f m against its ground: %s\n", up, what(s)); }
                if (grounded) {
                    const float gap = bottom - lowest(p.center.x - p.half.x, p.center.z - p.half.z, p.center.x + p.half.x, p.center.z + p.half.z) - std::max(lo.y, 0.0f);
                    if (gap > .05f) { ++floats; if (f4.more()) std::printf("    air of %.2f m under: %s\n", gap, what(s)); }
                }
                if (top < g + std::min(hi.y, .1f) - .3f) ++leans;
            }
            // Nothing lost by the cutting.
            const float was = 4 * s.half.x * s.half.z;
            if (std::fabs(x0 - lo.x) > .01f || std::fabs(x1 - hi.x) > .01f || std::fabs(z0 - lo.z) > .01f || std::fabs(z1 - hi.z) > .01f || std::fabs(area - was) > .01f * was + .001f) ++short_;
        }
        std::printf("  %zu solids become %zu in %.1f ms, %zu of them on the hill; in the street they leave their height by %.2f at most, walls end %.2f over the ground at most\n", plan.size(), pieces, 1000 * (now() - a), raised, stands, gapMost);
        check(raised > 300, "the hill has solids", (double)raised);
        std::printf("  %d posts by walls\n", posts);
        check(postMost < .02f, "a post by a wall ends where it is drawn", postMost);
        check(footMost < .02f, "and its foot is on the pavement", footMost);
        check(floats == 0, "none floats", floats);
        check(sunk == 0, "none is sunk by over .3 m", sunk);
        check(leans == 0, "the tops of the street's are over the ground", leans);
        check(open == 0, "walls reach the ground", open);
        check(topMost < .001f, "in a house all keep their height over the floor", topMost);
        check(short_ == 0, "the pieces of a solid cover what it covered", short_);
        check(moved == 0, "decks stay", moved);
        check(pieces < plan.size() * 2, "the cutting does not double them, ratio", (double)pieces / (double)plan.size());
    }

    // ---- what can be knocked down ---------------------------------------------
    {   // Its triangles are known by number: after the lifting they are still its own, whole, and on the ground.
        int things = 0, astray = 0, high = 0, shrunk = 0;
        auto area = [](const SimpleMeshData& m, const NyPart::Own& o) {
            double a = 0;
            for (uint32_t i = o.first; i + 2 < o.first + o.count && i + 2 < m.idx.size(); i += 3) a += length(cross(m.verts[m.idx[i + 1]].pos - m.verts[m.idx[i]].pos, m.verts[m.idx[i + 2]].pos - m.verts[m.idx[i]].pos));
            return a;
        };
        auto look = [&](NyPart& p, const std::vector<double>& was) {
            for (size_t k = 0; k < p.owned.size(); ++k) {
                const NyPart::Own& o = p.owned[k];
                if (!inHill(o.foot)) continue;
                ++things;
                const SimpleMeshData& m = p.sheet(o.sheet);
                float far_ = 0, low = 1e9f;
                for (uint32_t i = o.first; i < o.first + o.count; ++i) {
                    if (i >= m.idx.size()) { far_ = 1e9f; break; }
                    const Vec3 q = m.verts[m.idx[i]].pos;
                    far_ = std::max(far_, lengthXZ(q - o.foot)); low = std::min(low, q.y);
                }
                astray += far_ > 1.6f;
                // A banner and a glass hang high; nothing begins under the ground.
                const float g = Land::streetAt(o.foot.x, o.foot.z);
                high += low < g - .12f || low > g + 12.0f;
                if (!was.empty()) shrunk += std::fabs(area(m, o) - was[k]) > 1e-3 + .01 * was[k];
            }
        };
        for (const NyPart& p : d.parts) {
            if (p.owned.empty()) continue;
            NyPart c = p;
            std::vector<double> was;
            for (const NyPart::Own& o : c.owned) was.push_back(area(c.sheet(o.sheet), o));
            for (int s = 0; s < NyPart::kSheets; ++s) {
                std::vector<uint32_t> went;
                NyRelief::lift(c.sheet(s), false, &went);
                if (!went.empty()) for (NyPart::Own& o : c.owned) if (o.sheet == s) { const uint32_t end = went[(o.first + o.count) / 3]; o.first = went[o.first / 3]; o.count = end - o.first; }
            }
            look(c, was);
        }
        const int hung = things;
        int id = 0;
        for (const NyBlock* b : city.allBlocks()) {
            const int n = id++;
            bool near_ = false;
            for (const CityLamp& l : b->lamps) near_ = near_ || inHill(l.pos);
            if (!near_) continue;
            NewYorkRender::Chunk c;
            NewYorkRender::bakeFar(*b, city.cuts(), net, n, c);
            look(c, {});
        }
        std::printf("  %d pieces of things to knock down in the parts, %d in the blocks\n", hung, things - hung);
        check(things - hung > 20, "the hill has lamps to knock down", things - hung);
        check(astray == 0, "no triangle of another is taken for theirs", astray);
        check(high == 0, "they stand on the slope", high);
        check(shrunk == 0, "and none lost a part", shrunk);
    }

    // ---- what is drawn --------------------------------------------------------
    {
        size_t before = 0, after = 0;
        int parts = 0, nan = 0, turned = 0, was = 0;
        double spent = 0;
        for (const NyPart& p : d.parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            p.bounds(lo, hi);
            if (hi.x < NyRelief::kX0 || lo.x > NyRelief::kX1 || hi.z < NyRelief::kZ0 || lo.z > NyRelief::kZ1) continue;
            ++parts;
            std::vector<NyPart> one(1, p);
            const NyFaults a = nyCheck(one, false);
            const double s = now();
            for (SimpleMeshData& m : one[0].skin) NyRelief::lift(m);
            for (SimpleMeshData* m : { &one[0].glass, &one[0].paint, &one[0].glow }) NyRelief::lift(*m);
            spent += now() - s;
            const NyFaults b = nyCheck(one, false);
            before += a.tris; after += b.tris; nan += b.nan - a.nan; was += a.twisted;
            if (b.twisted > a.twisted) turned += b.twisted - a.twisted;
        }
        std::printf("  %d parts, %zu triangles become %zu, lifted in %.2f s; %d were inside out before\n", parts, before, after, spent, was);
        check(nan <= 0, "lifted normals are whole", nan);
        check(turned * 1000 < (int)std::min(after, (size_t)2000000000), "and look the same way, turned over", turned);
        check((double)after < 1.3 * (double)before, "the cutting costs little, times the triangles", (double)after / (double)std::max(before, (size_t)1));
    }

    // ---- the rooms -----------------------------------------------------------
    {
        int rooms = 0, broken = 0, places = 0, astray = 0;
        Few few;
        for (const NyRoom& r : d.rooms) {
            const Vec3 c = (r.lo + r.hi) * .5f;
            if (r.lo.y < -.6f || !NyRelief::raised(c, std::max(r.hi.x - r.lo.x, r.hi.z - r.lo.z))) continue;
            ++rooms;
            const float by = NyRelief::datum(Vec3(c.x, 1.0f, c.z));      // as main has it
            float worst = 0;
            for (float u : { .05f, .5f, .95f }) for (float v : { .03f, .5f, .97f }) for (float w : { .05f, .5f, .95f }) worst = std::max(worst, std::fabs(NyRelief::datum(Vec3(lerpf(r.lo.x, r.hi.x, u), lerpf(r.lo.y, r.hi.y, v), lerpf(r.lo.z, r.hi.z, w))) - by));
            if (worst > .001f) { ++broken; if (few.more()) std::printf("    '%s' at %.1f %.1f %.1f is torn by %.2f\n", r.name, c.x, r.lo.y, c.z, worst); }
            for (const NyPlace& p : d.places) {
                if (p.pos.x < r.lo.x || p.pos.x > r.hi.x || p.pos.z < r.lo.z || p.pos.z > r.hi.z || p.pos.y < r.lo.y - .2f || p.pos.y > r.hi.y) continue;
                ++places;
                if (std::fabs(NyRelief::datum(p.pos) - by) > .001f) { ++astray; if (few.more()) std::printf("    the place '%s' leaves its room '%s' by %.2f\n", p.name, r.name, NyRelief::datum(p.pos) - by); }
            }
        }
        std::printf("  %d rooms with %d places on the hill\n", rooms, places);
        check(rooms > 0, "there are rooms", rooms);
        check(broken == 0, "a room goes up in one piece", broken);
        check(astray == 0, "and its places with it", astray);
    }

    // ---- the walk: from the pavement in, as far as on the flat ------------------
    {
        int shops = 0, shut = 0, never = 0, others = 0, closed = 0, counters = 0;
        const double a = now();
        auto liftedAt = [](const Vec3& p) { return NyRelief::lifted(p); };
        for (const NyShopLot& s : city.shopLots()) {
            const Vec3 c(.5f * (s.at.x0 + s.at.x1), 0, .5f * (s.at.z0 + s.at.z1));
            const float hx = .5f * (s.at.x1 - s.at.x0), hz = .5f * (s.at.z1 - s.at.z0);
            if (!NyRelief::raised(c, std::max(hx, hz))) continue;
            ++shops;
            const Vec3 lo(s.at.x0 - 4, -1, s.at.z0 - 4), hi(s.at.x1 + 4, 20, s.at.z1 + 4);
            ReliefWalker hill(plan, d.cuts, lo, hi, true), flat(plan, d.cuts, lo, hi, false);
            const Vec3 edge = c + Vec3(s.out.x * hx, 0, s.out.z * hz), side(s.out.z, 0, s.out.x);
            auto from = [&](ReliefWalker& w) { int n = 0; for (float x : { 0.0f, 2.0f, -2.0f, 4.0f, -4.0f }) { const Vec3 q = edge + s.out * 1.6f + side * x; if ((n = w.flood(q.x, q.z)) > 200) break; } return n; };
            const int n = from(hill), m = from(flat);
            bool counter = false;
            for (const NyPlace& p : d.places) {
                if (!s.at.has(p.pos.x, p.pos.z) || p.pos.y > 2.0f || p.pos.y < -.6f) continue;
                const bool was = flat.reached(p.pos, p.use == NyUse::Seat ? .45f : .3f), is = hill.reached(liftedAt(p.pos), p.use == NyUse::Seat ? .45f : .3f);
                if (p.use == NyUse::Shop) { counter = true; ++counters; }
                if (!was) ++never;
                if (!is && (was || p.use == NyUse::Shop)) { ++shut; std::printf("    '%s' at %.1f %.1f: no way in on the hill (%d cells, flat %s, %d), level %.2f, pavement %.2f\n", p.name, p.pos.x, p.pos.z, n, was ? "there is" : "neither", m, NyRelief::floor(c.x, c.z), NyRelief::street(edge.x + s.out.x, edge.z + s.out.z)); }
            }
            if (!counter) { ++shut; std::printf("    the shop at %.1f %.1f has no counter\n", c.x, c.z); }
        }
        // Everything else one can use on the hill: whatever the flat plan lets one reach.
        for (const NyPlace& p : d.places) {
            if (p.pos.y > 2.0f || p.pos.y < -.6f || !NyRelief::raised(p.pos, 3.0f)) continue;
            bool shop = false;
            for (const NyShopLot& s : city.shopLots()) shop = shop || s.at.has(p.pos.x, p.pos.z);
            if (shop) continue;
            ++others;
            const Vec3 lo = p.pos - Vec3(26, 1, 26), hi = p.pos + Vec3(26, 20, 26);
            ReliefWalker hill(plan, d.cuts, lo, hi, true), flat(plan, d.cuts, lo, hi, false);
            // From the nearest open pavement: the first spot round about that leads far enough.
            bool was = false, is = false;
            for (int k = 0; k < 24 && !is; ++k) {
                const float t = TWO_PI * (float)k / 12.0f, r = k < 12 ? 22.0f : 14.0f;
                const Vec3 q = p.pos + Vec3(r * std::sin(t), 0, r * std::cos(t));
                if (NyRelief::lotAt(q.x, q.z)) continue;
                was = was || (flat.flood(q.x, q.z) >= 400 && flat.reached(p.pos, .45f));
                is = hill.flood(q.x, q.z) >= 400 && hill.reached(liftedAt(p.pos), .45f);
            }
            if (!was && !is) { ++never; continue; }
            if (!is) { ++closed; std::printf("    '%s' (use %d) at %.1f %.1f %.1f: reached on the flat, not on the hill\n", p.name, (int)p.use, p.pos.x, p.pos.y, p.pos.z); }
        }
        std::printf("  %d shops with %d counters and %d other places tried in %.1f s; %d are out of reach on the flat too\n", shops, counters, others, now() - a, never);
        check(shops > 0, "there are shops on the hill", shops);
        check(shut == 0, "from the pavement into every shop, up to the counter", shut);
        check(closed == 0, "and to everything else the flat city lets one reach", closed);
    }
    std::printf("%d of %d failed\n", g_bad, g_all);
    return g_bad ? 1 : 0;
}
