// ny_queens_homes.cpp - the third borough's houses: sound, cheap enough, clear of the
// roads and of the viaduct; the pavements still open; and number 7 Orchard Road walked
// from the street up to the last bedroom.
//   bash build_ny/queens/q.sh ny_queens_homes QueensHomes... -- terrace     a picture by its word
#include "ny_queens_common.cpp"
#include "../src/world/NyRoofsKit.h"
using namespace qt;

namespace {
// The bench's stand-in puts panes where it pleases; here they have to be where the game bakes them.
std::vector<NyPart> streets(const Bench& b) {
    std::vector<NyPart> out = nyStandIn(b.city);
    out.emplace_back();
    NyPart& p = out.back();
    for (const NyBlock& q : b.town.blocks) {
        nymesh::box(p.of(NySkin::Pavement), Vec3(.5f * (q.px0 + q.px1), -.008f, .5f * (q.pz0 + q.pz1)), Vec3(.5f * (q.px1 - q.px0), .012f,
            .5f * (q.pz1 - q.pz0)), Vec3(.5f, .5f, .48f));
        for (const NyBox& x : q.boxes) if (x.drawn) nymesh::box(p.of(x.skin), x.center, x.half, x.tint);
        for (const CityFacade& f : q.facades) {
            const nyhouse::Tier t{ f.center - f.half, f.center + f.half, Vec3(.4f, .4f, .4f), NySkin::Brick, f };
            for (int s = 0; s < 4; ++s) {
                if (!(f.faces & (1 << s))) continue;
                const nyhouse::Bays w = nyhouse::baysOf(t, s);
                const Vec3 up(0, 1, 0), o = s == 0 ? f.out : s == 1 ? -f.out : s == 2 ? cross(up, f.out) : -cross(up, f.out), rt = cross(up, o);
                auto at = [&](float x, float y, float z) { return Vec3(f.center.x, f.center.y - f.half.y + y,
                    f.center.z) + rt * x + o * (std::fabs(dot(o, f.half)) + z); };
                for (int r = 0; r < w.floors; ++r)
                    for (int c = 0; c < w.cols; ++c) {
                        const Vec3 m = at(w.x(c), w.y(r), .03f), u = rt * w.w, v = Vec3(0, w.h, 0);
                        nymesh::facing(p.of(NySkin::Metal), o, m - u - v, m + u - v, m + u + v, m - u + v, Vec3(.05f, .06f, .075f));
                        const Vec3 sill = at(w.x(c), w.y(r) - w.h - .06f, .1f);
                        nymesh::block(p.of(NySkin::Stone), sill, rt * (w.w + .094f), Vec3(0, .06f, 0), o * .09f, Vec3(.5f, .48f, .43f));
                    }
            }
        }
        for (const NyTree& t : q.trees) { NyPart& g = out.back(); trees(g, { t }); }
    }
    return out;
}
void clearance(const Bench& b, const NyDetail& d) {
    int rail = 0, runway = 0, strip = 0;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) for (const auto& v : m.verts) {
        if (v.pos.y > .1f && v.pos.x >= 3590 && v.pos.z > 1486 && v.pos.z < 1514 && rail++ < 3) std::printf("        on the railway: %.1f %.1f %.1f\n", v.pos.x, v.pos.y, v.pos.z);
        if (v.pos.x > 3560 && v.pos.z > 1750.5f && runway++ < 3) std::printf("        under the aeroplanes: %.1f %.1f %.1f\n", v.pos.x, v.pos.y,
            v.pos.z);
        if (v.pos.x > 2150 && v.pos.x < 3520 && v.pos.z > 1484.5f && v.pos.z < 1515.5f && !b.overLane(v.pos,
            5) && strip++ < 3) std::printf("        in the viaduct's ground: %.1f %.1f %.1f\n", v.pos.x, v.pos.y, v.pos.z);
    }
    check(rail == 0, "clear of the railway to the east", rail);
    check(runway == 0, "clear of where the aeroplanes land", runway);
    check(strip == 0, "clear of the viaduct's ground", strip);
    // From the building line to a metre and a half from the kerb nothing may stand, but a canopy's brass.
    int shut = 0;
    for (const House& h : b.town.houses) {
        if (h.kind != Home::Terrace && h.kind != Home::Detached) continue;
        const queenspart::Front q(h);
        for (float x = -q.half; x <= q.half; x += .5f) {
            const Vec3 a = q.p(x, 0, h.front + 1.4f);
            for (const NewYork::Solid& s : d.solids) if (std::fabs(a.x - s.center.x) < s.half.x + .9f && std::fabs(a.z - s.center.z) < s.half.z + .9f && s.center.y - s.half.y < 1.9f) { if (shut++ < 4) std::printf("        on the pavement: %.1f %.1f\n", a.x, a.z); break; }
        }
    }
    check(shut == 0, "two metres of pavement left before every house", shut);
}
} // namespace

int main(int argc, char** argv) {
    Bench b;
    const NyDetail d = audit(b, "homes", homes, Budget{ 1040000, 150000, 60000, 380 });
    clearance(b, d);
    size_t homely = 0;
    for (const NyRoom& r : d.rooms) homely += r.home;
    check(homely == d.rooms.size() && homely >= 7, "every room is somebody's home", (double)homely);

    const float X = 2900, Z = 1669;
    const Vec3 street(X + 5, 0, Z - 1.5f);
    walk(b, d, "in at the door of 7 Orchard Road, to every room, and out at the back", Vec3(X - 12, -1, Z - 6.07f), Vec3(X + 26, 9, Z + 40), street,
         { { X + 1.7f, .36f, Z + 6.2f }, { X + 6, .36f, Z + 7.0f }, { X + 8.2f, .36f, Z + 12.4f }, { X + 1.6f, .36f, Z + 12.4f },
             { X + 1.5f, 3.24f, Z + 12.3f }, { X + 1.5f, 3.24f, Z + 6 },
           { X + 5, 3.24f, Z + 7 }, { X + 6, 3.24f, Z + 13.2f }, { X + 1.7f, 3.24f, Z + 14.6f }, { X + 5, 0, Z + 21 } });
    // Along a pavement, and up on to a neighbour's porch or stoop.
    for (Home kind : { Home::Terrace, Home::Detached }) {
        int seen = 0, up = 0;
        for (const House& h : b.town.houses) {
            if (h.kind != kind || ++seen % 60 != 7) continue;
            const queenspart::Front q(h);
            const Vec3 at = q.p(0, 0, h.front + 1.4f), side = q.p(q.half * 1.0f, 0, h.front + 1.4f);
            NyWalker w(b.city, d, Vec3(at.x - 14, -1, at.z - 14), Vec3(at.x + 14, 4, at.z + 14));
            w.flood(at);
            bool any = false;
            // The walker lifts its foot 20 cm, a man in the game 45: a stoop is reached at its lowest step.
            for (float x = -q.half + .5f; x < q.half - .4f; x += .2f) any = any || (kind == Home::Terrace ? w.reached(q.p(x, 0, 2.95f),
                .1f) : w.reached(q.p(x, .36f, .8f)) || w.reached(q.p(x, .36f, 1.5f)) || w.reached(q.p(x, .18f, 2.2f)) || w.reached(q.p(x, .18f,
                1.3f)));
            up += any && w.reached(side);
            if (!any) std::printf("        no way up: look %d at %.1f %.1f\n", h.look, at.x, at.z);
        }
        check(up == (seen + 53) / 60,
            kind == Home::Terrace ? "one can come in at the gates of the terraces" : "one can climb the porches of the wooden houses", up);
    }
    for (const House& h : b.town.houses) if (h.kind == Home::Detached && h.look % 131 == 5) std::printf("        ice cream van on the drive at %.1f %.1f, its house looks %.0f %.0f\n", h.at.x0, h.at.z0, h.out.x, h.out.z);
    std::printf("open house: seats and looks\n");
    for (const NyPlace& p : d.places) std::printf("        %.1f %.1f %.1f  %s\n", p.pos.x, p.pos.y, p.pos.z, p.name);

    struct Shot { const char* word; Vec3 eye, to; float fov; };
    auto pickHouse = [&](Home k, int n) { for (const House& h : b.town.houses) if (h.kind == k && h.at.x0 > 2300 && n-- == 0) return h;
        return b.town.houses.front(); };
    const House ter = pickHouse(Home::Terrace, 30), det = pickHouse(Home::Detached, 20), fla = pickHouse(Home::Flats, 6);
    const queenspart::Front a(ter), c(det), e(fla);
    const queenspart::Front t1(pickHouse(Home::Terrace, 118)), t2(pickHouse(Home::Terrace, 230)), t3(pickHouse(Home::Terrace, 420)),
        t4(pickHouse(Home::Terrace, 530)), d1(pickHouse(Home::Detached, 75)), d2(pickHouse(Home::Detached, 160));
    // The first house of a builder's group of a given drawing: 0 porch, 1 bay, 2 hood, 3 vestibule, 4 timbered.
    auto group = [&](uint32_t style) {
        for (size_t i = 200; i + 1 < b.town.houses.size(); ++i) {
            const House &h = b.town.houses[i], &o = b.town.houses[i - 1];
            if (h.kind == Home::Terrace && h.out.z != 0 && h.at.x0 - o.at.x1 > .3f && (seedAt(h.at.x0, h.at.z0,
                31) >> 4) / 7 % 5 == style) return b.town.houses[i + 1];
        }
        return b.town.houses.front();
    };
    const queenspart::Front s0(group(0)), s1(group(1)), s3(group(3));
    // The first hydrant that has been opened: the fourth of every nine on a quiet street.
    Vec3 tap, tapOut;
    int seen = 0;
    for (const NyBlock& q : b.town.blocks) for (const CityFixture& f : q.fixtures) {
        if ((q.zone != NyZone::Brownstone && q.zone != NyZone::Frame) || f.kind != FixtureKind::Hydrant || f.out.z == 0) continue;
        bool quiet = false;
        for (int i = 0; i < kRows; ++i) quiet = quiet || (!wideZ(i) && i != kMeridian && std::fabs(kZ[i] - f.base.z - f.out.z * 5.2f) < .5f);
        if (quiet && ++seen % 9 == 4 && seen < 9) { tap = f.base; tapOut = f.out; }
    }
    std::printf("        %d hydrants on quiet streets, one open at %.1f %.1f\n", seen, tap.x, tap.z);
    const Shot shots[] = {
        { "van", { 2582.0f, 1.8f, 1662.0f }, { 2598.0f, 1.4f, 1671.0f }, 62 }, { "hydrant", tap + tapOut * 9 + Vec3(-3, 1.8f, 0),
            tap + tapOut * 1.5f, 60 },
        { "porch", s0.p(4, 1.9f, 12), s0.p(-2, 2.2f, 0), 66 }, { "bay", s1.p(4, 1.9f, 12), s1.p(-2, 2.6f, 0), 66 }, { "vest", s3.p(4, 1.9f, 10),
            s3.p(-2, 2.0f, 0), 66 },
        { "t1", t1.p(4, 2.2f, 14), t1.p(-3, 2.6f, 0), 66 }, { "t2", t2.p(4, 2.2f, 14), t2.p(-3, 2.6f, 0), 66 }, { "t3", t3.p(4, 2.2f, 14),
            t3.p(-3, 2.6f, 0), 66 }, { "t4", t4.p(4, 2.2f, 14), t4.p(-3, 2.6f, 0), 66 }, { "t3_back", t3.p(-22, 12, -t3.deep - 26),
            t3.p(6, 0, -t3.deep - 6), 66 },
        { "d1", d1.p(5, 2.2f, 15), d1.p(-4, 2.8f, 0), 66 }, { "d2", d2.p(5, 2.2f, 15), d2.p(-4, 2.8f, 0), 66 },
        { "terrace", a.p(-9, 1.7f, 12), a.p(5, 2.6f, 0), 62 }, { "terrace_across", a.p(0, 1.7f, 17), a.p(0, 3.2f, 0), 60 },
            { "terrace_door", a.p(-2, 1.7f, 6.0f), a.p(1, 1.6f, 0), 62 },
        { "terrace_back", a.p(-14, 11, -34), a.p(6, 1, -14), 60 }, { "terrace_air", a.p(-40, 30, 40), a.p(14, 0, -6), 55 },
        { "detached", c.p(-12, 1.7f, 12), c.p(4, 3.0f, 0), 62 }, { "detached_across", c.p(0, 1.7f, 19), c.p(0, 3.4f, 0), 60 },
            { "detached_door", c.p(-5, 1.7f, 7), c.p(1, 1.8f, 0), 62 },
        { "detached_back", c.p(-16, 12, -38), c.p(4, 1, -16), 60 }, { "detached_air", c.p(-45, 32, 45), c.p(14, 0, -8), 55 },
        { "flats", e.p(-12, 1.7f, 14), e.p(2, 4.0f, 0), 66 }, { "flats_door", e.p(-3, 1.7f, 9), e.p(0, 2.2f, 0), 62 },
            { "flats_back", e.p(-15, 10, -e.deep - 5.5f), e.p(6, 2, -e.deep - 2.5f), 72 }, { "flats_roof", e.p(-30, 36, 34), e.p(0, 16, -6), 60 },
        { "house", { X + 1, 1.7f, Z - 8 }, { X + 6, 3, Z + 6 }, 66 }, { "house_door", { X + 4, 1.7f, Z + .8f }, { X + 1.8f, 1.6f, Z + 6 }, 66 },
        { "hall", { X + 1.6f, 1.96f, Z + 5.8f }, { X + 2.6f, 2.0f, Z + 12 }, 76 }, { "living", { X + 10.2f, 1.96f, Z + 5.9f },
            { X + 5, 1.0f, Z + 10 }, 78 }, { "living2", { X + 4.0f, 1.96f, Z + 10.2f }, { X + 8.0f, 1.0f, Z + 6 }, 78 },
        { "kitchen", { X + 4.0f, 1.96f, Z + 11.2f }, { X + 9.0f, 1.1f, Z + 15 }, 78 }, { "landing", { X + 1.5f, 4.84f, Z + 12.6f },
            { X + 2.4f, 3.8f, Z + 7 }, 78 },
        { "bed", { X + 4.0f, 4.84f, Z + 5.9f }, { X + 8.2f, 4.0f, Z + 10 }, 78 }, { "boys", { X + 4.0f, 4.84f, Z + 15.4f },
            { X + 9, 4.0f, Z + 11.5f }, 78 }, { "bath", { X + 1.4f, 4.84f, Z + 13.6f }, { X + 2.8f, 3.9f, Z + 15.8f }, 80 },
        { "yard", { X + 2, 1.7f, Z + 26 }, { X + 7, 2.2f, Z + 16 }, 72 }, { "party", { 3196, 1.7f, 1665.6f }, { 3225, 2.2f, 1662 }, 66 },
            { "party_air", { 3185, 16, 1660 }, { 3230, 1, 1661 }, 60 },
        { "east", { 3535, 26, 1340 }, { 3720, 14, 1330 }, 62 }, { "east_high", { 3480, 90, 1250 }, { 3780, 10, 1430 }, 62 },
            { "borough", { 2500, 140, 1050 }, { 2900, 0, 1500 }, 60 },
    };
    std::vector<NyPart> round;
    for (const Shot& s : shots) {
        if (!wants(argc, argv, s.word) && !wants(argc, argv, "pictures")) continue;
        if (round.empty()) round = streets(b);
        std::vector<NyPart> all = round;
        all.insert(all.end(), d.parts.begin(), d.parts.end());
        trees(all[0], d.trees);
        nyPicture(all, s.eye, s.to, s.fov, (std::string("homes_") + s.word + ".bmp").c_str());
    }
    return done();
}
