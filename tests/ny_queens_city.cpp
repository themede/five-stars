// ny_queens_city - the third borough as a part of the whole city: what the harbour, the
// second borough, the shops and the parking make does not stand in it, the collision pool
// holds from end to end, and what the map asks is answered. Needs the borough wired in.
//
//   bash build_ny/queens/wire/w.sh ny_queens_city
#include "ny_queens_common.cpp"
#include "../src/world/NyParts.h"
#include <chrono>
using namespace qt;

int main(int argc, char** argv) {
    Bench b;
    NyDetail d, own;
    buildNyParts(b.city, b.net, d);
    buildQueens(b.city, b.net, own);
    std::printf("== the borough in the city\n");
    int blocks = 0;
    for (const NyBlock& q : b.town.blocks) for (const NyBlock& c : b.city.kings()) blocks += c.x0 == q.x0 && c.z0 == q.z0 && c.boxes.size() == q.boxes.size();
    check(blocks == (int)b.town.blocks.size(), "its blocks are the city's", blocks);
    check(!std::strcmp(b.city.placeName(Vec3(2700, 0, 1330)), queens::placeName(Vec3(2700, 0, 1330))), "its places have their names");
    check(!std::strcmp(b.city.placeName(Vec3(1200, 14, 1240)), "Meridian Bridge"), "so has its bridge");
    // Everything in `d` that is not in `own`: other parts' solids. Not to stand in the borough's own.
    struct Key { float a, b, c, h; bool operator<(const Key& o) const { return std::tie(a, b, c, h) < std::tie(o.a, o.b, o.c, o.h); } };
    auto key = [](const NewYork::Solid& s) { return Key{ s.center.x, s.center.y, s.center.z, s.half.y }; };
    std::map<Key, int> mine;
    for (const NewYork::Solid& s : own.solids) mine[key(s)]++;
    std::vector<NewYork::Solid> theirs;
    for (const NewYork::Solid& s : d.solids) if (s.center.x > 1880 && s.center.z > 905 && !mine.count(key(s))) theirs.push_back(s);
    std::printf("        %zu solids of other parts beyond the river north of z 905\n", theirs.size());
    int in = 0, lane = 0;
    for (const NewYork::Solid& s : theirs) {
        bool hit = false;
        for (const NewYork::Solid& o : own.solids)
            hit = hit || std::min({ s.half.x + o.half.x - std::fabs(s.center.x - o.center.x),
                s.half.y + o.half.y - std::fabs(s.center.y - o.center.y), s.half.z + o.half.z - std::fabs(s.center.z - o.center.z) }) > .12f;
        if (hit && in++ < 8) std::printf("        in something of the borough's: %.1f %.1f %.1f (%.1f %.1f %.1f)\n", s.center.x, s.center.y,
            s.center.z, s.half.x, s.half.y, s.half.z);
        if (s.center.y - s.half.y < 4 && s.center.y + s.half.y > -.5f /* not a tunnel or a hall under it */ && b.overLane(s.center) && lane++ < 8) std::printf("        in a street: %.1f %.1f %.1f\n", s.center.x,
            s.center.y, s.center.z);
    }
    check(in == 0, "other parts' solids in the borough's", in);
    check(lane == 0, "other parts' solids in its streets", lane);
    // What is drawn there and is nobody's in the borough: the old make-believe bank.
    size_t strange = 0, high = 0;
    std::map<std::tuple<float, float, float>, int> corners;
    for (const NyPart& p : own.parts) for (const SimpleMeshData& m : p.skin) if (!m.verts.empty()) corners[{ m.verts[0].pos.x, m.verts[0].pos.y,
        m.verts[0].pos.z }]++;
    std::map<std::pair<int, int>, size_t> where;
    for (const NyPart& p : d.parts)
        for (const SimpleMeshData& m : p.skin) {
            if (m.verts.empty() || corners.count({ m.verts[0].pos.x, m.verts[0].pos.y, m.verts[0].pos.z })) continue;
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const Vec3 c = (m.verts[m.idx[i]].pos + m.verts[m.idx[i + 1]].pos + m.verts[m.idx[i + 2]].pos) * (1 / 3.0f);
                if (c.x > 2000 && c.z > 990 && c.x < 3590 && c.z < 1990) { ++strange; high += c.y > 1; if (c.y > 1 && high % 1500 == 1) std::printf("        something %.1f %.1f %.1f\n", c.x, c.y, c.z); where[{ (int)(c.x / 200) * 200, (int)(c.z / 200) * 200 }]++; }
            }
        }
    for (const auto& [w, n] : where) if (n > 2000) std::printf("        %zu triangles of other parts about %d %d\n", n, w.first, w.second);
    std::printf("        %zu triangles of other parts drawn in it, %zu of them higher than a kerb\n", strange, high);
    // The road of the new bridge crosses the old shore: nothing of the harbour's in it, or in what is sailed.
    int over_ = 0;
    for (const NyPart& p : d.parts)
        for (const SimpleMeshData& m : p.skin) {
            if (m.verts.empty() || corners.count({ m.verts[0].pos.x, m.verts[0].pos.y, m.verts[0].pos.z })) continue;
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const Vec3 c = (m.verts[m.idx[i]].pos + m.verts[m.idx[i + 1]].pos + m.verts[m.idx[i + 2]].pos) * (1 / 3.0f);
                DeckHit h;
                if (c.x > 690 && c.x < 2300 && c.z > 965 && c.z < 1260 && b.city.decks().below(c.x, c.z, 60,
                    h) && c.y > h.y - 1.2f && c.y < h.y + 5 && over_++ < 8)
                    std::printf("        on the bridge: %.1f %.1f %.1f\n", c.x, c.y, c.z);
            }
        }
    check(over_ == 0, "triangles of other parts on the bridge's road", over_);
    auto all = makeNyMovers();
    all.erase(all.end() - 2);                             // the borough's own; the public buildings come last
    int ashore = 0;
    for (double t = 1000; t < 4600; t += 4)
        for (auto& m : all) {
            m->update(t, 14, Vec3(1900, 2, 1300));
            for (const NyModel& k : m->models) for (const Mat4& a : k.at) {
                const Vec3 p = transformPoint(a, Vec3());
                if (p.x < 1700 || p.x > 3590 || p.z < 960 || p.z > 1990 || p.y > 12) continue;
                bool hit = p.x > kBankX + 4;
                for (const NewYork::Solid& s : own.solids) hit = hit || (std::fabs(s.center.x - p.x) < s.half.x + 3 && std::fabs(s.center.z - p.z) < s.half.z + 3);
                if (hit && ashore++ < 6) std::printf("        something of the old city's moves at %.1f %.1f %.1f, second %.0f\n", p.x, p.y, p.z, t);
            }
        }
    check(ashore == 0, "boats and trains of the old city that run into it", ashore);
    // ---- the pool, over all the land there is ----
    b.city.addSolids(d.solids);
    std::vector<NewYork::Solid> close;
    int most = 0, over = 0;
    Vec3 at;
    for (float x = -690; x < 3620; x += 32)
        for (float z = -990; z < 2010; z += 32) {
            if (x > 900 && x < 1840) continue;
            b.city.solidsNear(Vec3(x, 0, z), b.city.cfg.solidLoad, close);
            over += (int)close.size() > b.city.cfg.solidSlots;
            if ((int)close.size() > most) { most = (int)close.size(); at = Vec3(x, 0, z); }
            if ((int)close.size() > b.city.cfg.solidSlots && over < 8) std::printf("        %zu boxes round %.0f %.0f\n", close.size(), x, z);
        }
    std::printf("        most round %.0f %.0f\n", at.x, at.z);
    check(over == 0, "places over the pool; the most asked for is", most);
    if (wants(argc, argv, "pictures")) {
        picture(b, d, "city_shore", Vec3(1300, 60, 1000), Vec3(2100, 5, 1300), 62);
        picture(b, d, "city_gate", Vec3(1990, 1.7f, 900), Vec3(1990, 6, 1100), 66);
    }
    return done();
}
