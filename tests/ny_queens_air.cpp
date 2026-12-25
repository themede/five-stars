// ny_queens_air.cpp - Marsh Point Airfield and the Meridian Bridge: whether nine
// minutes of timetable can be flown without two things meeting, whether one can walk
// through the terminal and up to its roof, and whether the bridge leaves its road clear.
//
//   bash build_ny/queens/q.sh ny_queens_air ... -- <word>    a picture for each word
#include "ny_queens_common.cpp"
#include "../src/world/QueensAir.h"

using namespace qt;
using namespace pm::queenspart::air;

namespace {
// A body as a handful of points along it and its wings.
std::vector<Vec3> bodyOf(const PlaneAt& a) {
    const Shape& s = shapeOf(a.kind);
    const Mat4 m = nykit::pose(a.pos, a.yaw, a.pitch, a.roll);
    std::vector<Vec3> p;
    for (float z = s.tail; z <= s.nose + .1f; z += (s.nose - s.tail) / 12) p.push_back(transformPoint(m, Vec3(0, s.axle, z)));
    for (int k = 1; k <= 4; ++k) for (float e : { -1.0f, 1.0f }) p.push_back(transformPoint(m, Vec3(e * s.span * .125f * (float)k, s.axle,
        -.6f * (float)k)));
    return p;
}
bool grounded(const PlaneAt& a) { return a.pos.y < .5f; }
bool onRunway(const PlaneAt& a) {
    if (a.pos.y > 25 || a.pos.x < kRunwayX0 - 30 || a.pos.x > kRunwayX1 + 30) return false;
    for (const Vec3& p : bodyOf(a)) if (std::fabs(p.z - kRunwayZ) < kRunwayHalf) return true;
    return false;
}

void timetable() {
    std::printf("== the timetable, %.0f s of it\n", kAirDay);
    const double dt = .1, from = 5000;
    std::vector<PlaneAt> last(kPlanes), before(kPlanes);
    int two = 0, jumps = 0, jerks = 0, low = 0, spires = 0, nose = 0, bank = 0, wheelsUp = 0;
    float air_ = 1e9f, ground = 1e9f, top = 0, fastTaxi = 0, hardest = 0;
    int landed[kPlanes] = {}, left[kPlanes] = {};
    std::string when, whenG;
    for (int f = 0; f < (int)(kAirDay / dt) + 5; ++f) {
        std::vector<PlaneAt> now;
        std::vector<std::vector<Vec3>> body;
        for (int i = 0; i < kPlanes; ++i) { now.push_back(plane(from + dt * f, i)); body.push_back(bodyOf(now.back())); }
        int busy = 0;
        for (int i = 0; i < kPlanes; ++i) if (now[(size_t)i].there && onRunway(now[(size_t)i])) ++busy;
        if (busy > 1 && two++ % 40 == 0) { std::printf("        %.1f s: %d on the runway:", dt * f, busy); for (int i = 0; i < kPlanes;
            ++i) if (onRunway(now[(size_t)i])) std::printf(" %d (phase %d, x %.0f, y %.0f)", i, (int)now[(size_t)i].phase, now[(size_t)i].pos.x,
            now[(size_t)i].pos.y); std::printf("\n"); }
        for (int i = 0; i < kPlanes; ++i) for (int j = i + 1; j < kPlanes; ++j) {
            const PlaneAt &a = now[(size_t)i], &b = now[(size_t)j];
            if (!a.there || !b.there) continue;
            float d = 1e9f;
            for (const Vec3& p : body[(size_t)i]) for (const Vec3& q : body[(size_t)j]) d = std::min(d, length(p - q));
            char line[120];
            std::snprintf(line, sizeof(line), "%d (phase %d) and %d (phase %d) at %.1f s, x %.0f z %.0f y %.0f", i, (int)a.phase, j, (int)b.phase,
                dt * f, a.pos.x, a.pos.z, a.pos.y);
            if (grounded(a) || grounded(b)) {                            // one on the taxiway while one lands beside it: 53 m less two half spans
                if (d < ground) { ground = d; whenG = line; } }
            else if (d < air_) { air_ = d; when = line; }
        }
        for (int i = 0; i < kPlanes; ++i) {
            const PlaneAt &a = now[(size_t)i], &p = last[(size_t)i], &o = before[(size_t)i];
            if (!a.there) continue;
            if (a.phase == AirPhase::TaxiIn || a.phase == AirPhase::TaxiOut) fastTaxi = std::max(fastTaxi, a.speed);
            if (std::fabs(a.pitch) > .32f && nose++ % 60 == 0) std::printf("        %d at %.1f s: pitch %.2f\n", i, dt * f, a.pitch);
            if ((std::fabs(a.roll) > .56f || (a.pos.y < 8 && std::fabs(a.roll) > .06f)) && bank++ % 60 == 0) std::printf("        %d at %.1f s: roll %.2f, %.0f m up\n", i, dt * f, a.roll, a.pos.y);
            if (a.pos.y < 40 && a.pos.y > .5f && a.gear < .5f && a.phase == AirPhase::Final) ++wheelsUp;
            if (f && p.there) {
                const float v = length(a.pos - p.pos) / (float)dt;
                top = std::max(top, v);
                if ((v > 110 || std::fabs(v - a.speed) > 3 + .05f * a.speed) && jumps++ < 6) std::printf("        %d at %.1f s, phase %d: moves %.1f m/s, says %.1f\n", i, dt * f, (int)a.phase, v, a.speed);
                float turn = std::fabs(std::remainder(a.yaw - p.yaw, TWO_PI));
                if ((turn > .06f || std::fabs(a.pitch - p.pitch) > .02f || std::fabs(a.roll - p.roll) > .03f) && jumps++ < 6) std::printf("        %d at %.1f s, phase %d: turns %.3f, pitches %.3f, rolls %.3f in a tenth\n", i, dt * f, (int)a.phase, turn, a.pitch - p.pitch, a.roll - p.roll);
                if (f > 1 && o.there) {
                    const float pull = length(a.pos - p.pos * 2 + o.pos) / (float)(dt * dt);
                    hardest = std::max(hardest, pull);
                    if (pull > 7.5f && jerks++ < 6) std::printf("        %d at %.1f s, phase %d: %.1f m/s2\n", i, dt * f, (int)a.phase, pull);
                }
                if (p.pos.y > .3f && a.pos.y <= .3f) ++landed[i];
                if (p.pos.y <= .3f && a.pos.y > .3f) ++left[i];
            }
            for (const Vec3& q : body[(size_t)i]) {
                if (q.z > 2050 && q.z < 2240 && q.x > 690 && q.x < 3310 && q.y < 80 && low++ < 4) std::printf("        %d at %.1f s: %.0f m over the hills' feet at x %.0f z %.0f\n", i, dt * f, q.y, q.x, q.z);
                // The two far bridges, trusses, cables and all.
                const bool by = (std::fabs(q.z - 1850) < 35 && q.x > 560 && q.x < 1950 && q.y < 112) || (std::fabs(q.z - 1500) < 35 && q.x > 280 && q.x < 2180 && q.y < 118);
                if (by && spires++ < 4) std::printf("        %d at %.1f s: %.0f m up by the far bridges at x %.0f z %.0f\n", i, dt * f, q.y, q.x,
                    q.z);
            }
        }
        before = last; last = now;
    }
    check(two == 0, "tenths of a second with two on the runway", two);
    std::printf("        nearest in the air: %s\n        nearest on the ground: %s\n", when.c_str(), whenG.c_str());
    check(air_ > 150, "metres between any two when both fly", air_);
    check(ground > 6, "metres between any two on the ground", ground);
    check(jumps == 0, "leaps, or speeds that are not so", jumps);
    check(jerks == 0, "pushes no aeroplane gives", hardest);
    check(top < 100, "fastest, m/s", top);
    check(fastTaxi < 16, "fastest taxi, m/s", fastTaxi);
    check(nose == 0 && bank == 0, "too steep, or banked near the ground", nose + bank);
    check(wheelsUp == 0, "over the fence without wheels", wheelsUp);
    check(low == 0, "too low over the hills", low);
    check(spires == 0, "too near the far bridges", spires);
    int turns = 0;
    for (int i = 0; i < kLiners; ++i) turns += landed[i] == 1 && left[i] == 1;
    check(turns == kLiners, "airliners that come once and go once", turns);
    check(landed[5] == 2 && left[5] == 2, "circuits of the light aeroplane", landed[5]);
}

// The ground crew against moving aeroplanes and each other. Told apart by their range.
void crews() {
    std::printf("== the ground crew\n");
    auto ride = planes();
    std::vector<NyModel> all;
    ride->models(all);
    int hit = 0, clash = 0, people = 0;
    float close = 1e9f, closest = 1e9f;
    for (double t = 7000; t < 7000 + kAirDay; t += .2) {
        ride->pose(all, t, 12);
        struct One { Vec3 p; float r; size_t model; };
        std::vector<One> cars;
        for (size_t k = 0; k < all.size(); ++k) {
            const float r = all[k].part.range;
            if (r != 320 && r != 260 && r != 130) continue;
            for (const Mat4& m : all[k].at) cars.push_back({ transformPoint(m, Vec3()), r == 130 ? .3f : 1.3f, k });
        }
        for (int i = 0; i < kPlanes; ++i) {
            const PlaneAt a = plane(t, i);
            if (!a.there || a.pos.y > 4 || a.speed < .3f || a.phase == AirPhase::Pushback) continue;
            const std::vector<Vec3> body = bodyOf(a);
            for (const One& c : cars) for (const Vec3& q : body) { const float d = lengthXZ(q - c.p) - c.r; if (d < close) close = d;
                if (d < 2 && hit++ % 50 == 0) std::printf("        %.1f s: model %zu %.1f m from aeroplane %d (phase %d) at %.0f %.0f\n", t - 7000,
                c.model, d, i, (int)a.phase, c.p.x, c.p.z); }
        }
        for (size_t i = 0; i < cars.size(); ++i) for (size_t j = i + 1; j < cars.size(); ++j) {
            if (std::fabs(cars[i].p.y - cars[j].p.y) > 1.5f) continue;
            const float d = lengthXZ(cars[i].p - cars[j].p),
                need = cars[i].r < 1 && cars[j].r < 1 ? .3f : cars[i].r < 1 || cars[j].r < 1 ? 1.35f : 2.3f;
            if (d - need < closest) closest = d - need;
            if (d < need) {
                // on the steps
                if (cars[i].r < 1 != cars[j].r < 1 && (all[cars[i].model].part.range == 320 || all[cars[j].model].part.range == 320)) continue;
                if (cars[i].r < 1 && cars[j].r < 1 && people % 30 == 0) std::printf("        %.1f s: %zu and %zu at %.1f %.1f %.1f\n", t - 7000,
                    cars[i].model, cars[j].model, cars[i].p.x, cars[i].p.y, cars[i].p.z);
                ++(cars[i].r < 1 && cars[j].r < 1 ? people : clash);
                if (clash < 400 && clash % 40 == 1) std::printf("        %.1f s: models %zu and %zu %.1f m apart at %.0f %.0f\n", t - 7000,
                    cars[i].model, cars[j].model, d, cars[i].p.x, cars[i].p.z); }
        }
    }
    check(hit == 0, "crew in the way of an aeroplane that moves", close);
    check(clash == 0, "two lorries in one place", clash);
    check(people == 0, "people in one another", people);
}

void lowGround(const NyDetail& d) {
    int high = 0, under = 0;
    for (const NyPart& p : d.parts) {
        auto look = [&](const SimpleMeshData& m) {
            for (const SimpleVertex& v : m.verts) {
                const float off = std::fabs(v.pos.z - kRunwayZ);
                if (v.pos.x > kRunwayX0 && v.pos.x < kRunwayX1 && off < 60 && v.pos.y > 1.5f && high++ < 4) std::printf("        %.1f m high at %.0f %.0f\n", v.pos.y, v.pos.x, v.pos.z);
                if (v.pos.x >= kRunwayX1 && off < 60 && v.pos.y > 1.6f + .03f * (v.pos.x - kRunwayX1) && under++ < 4) std::printf("        %.1f m high under the approach at %.0f %.0f\n", v.pos.y, v.pos.x, v.pos.z);
            }
        };
        for (const SimpleMeshData& m : p.skin) look(m);
        look(p.glow);
    }
    check(high == 0, "corners over 1.5 m within 60 m of the runway's middle", high);
    check(under == 0, "corners into the approach", under);
}

void roadClear(const Bench& b, const NyDetail& d) {
    int in = 0, mast = 0, boats = 0, seen = 0;
    float feet = 0, lowest = 1e9f;
    for (const NyPart& p : d.parts) {
        auto look = [&](const SimpleMeshData& m) {
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const Vec3 A = m.verts[m.idx[i]].pos, B = m.verts[m.idx[i + 1]].pos, C = m.verts[m.idx[i + 2]].pos;
                // Big triangles are looked at all over: a strut has corners only at its ends.
                const int n = std::max(1, (int)std::ceil(std::max({ length(B - A), length(C - B), length(A - C) }) / .8f));
                for (int u = 0; u <= n; ++u) for (int v = 0; v + u <= n; ++v) {
                    const Vec3 q = A + (B - A) * ((float)u / n) + (C - A) * ((float)v / n);
                    ++seen;
                    feet = std::min(feet, q.y);
                    if (q.x > 1405 && q.x < 1635 && q.z > 930 && q.z < 1180) ++boats;
                    if (q.x < 815) continue;
                    const float off = std::fabs(q.z - kBridgeZ), over = q.y - deckY(q.x);
                    if (off < 8.45f && over > .05f && over < 5.8f && q.x < 1990 && in++ < 5) std::printf("        on the road: %.1f %.1f %.1f, %.1f over it\n", q.x, q.y, q.z, over);
                    if (off < 8.45f && over > .05f) lowest = std::min(lowest, over);
                    if (off < 4 && over > 0 && over < 9.9f && q.x < 1990) ++mast;
                }
            }
        };
        for (const SimpleMeshData& m : p.skin) look(m);
        look(p.glow);
    }
    int solids = 0;
    for (const NewYork::Solid& s : d.solids)
        for (float x = std::max(816.0f, s.center.x - s.half.x); x <= s.center.x + s.half.x; x += .5f) {
            const float y = deckY(x), off = std::max(0.0f, std::fabs(s.center.z - kBridgeZ) - s.half.z);
            if (off < 8.45f && s.center.y + s.half.y > y + .02f && s.center.y - s.half.y < y + 5.8f) { ++solids; break; }
        }
    check(in == 0, "points of steel over the road under 5.8 m", in);
    check(solids == 0, "solids on the road", solids);
    check(mast == 0, "steel where the median's lamps stand", mast);
    std::printf("        the lowest thing across is %.2f m over the road (%d points looked at)\n", lowest, seen);
    check(boats == 0, "anything where the yachts sail", boats);
    check(feet <= -12, "how deep the piers go", feet);
    int col = 0;
    for (const Decks::Bent& c : b.city.decks().bents()) for (const NewYork::Solid& s : d.solids)
        if (c.top.x > 860 && c.top.x < 1895 && std::fabs(c.top.z - kBridgeZ) < 12 && std::fabs(c.top.x - s.center.x) < s.half.x + .3f && std::fabs(s.center.z - c.top.z) < s.half.z + 1 && s.center.y + s.half.y > 4) ++col;
    check(col == 0, "piers of mine round the slab's own columns", col);
    int wet = 0;
    for (const NyTree& t : d.trees) wet += t.pos.y + t.height > deckY(t.pos.x) - 1 && std::fabs(t.pos.z - kBridgeZ) < 14;
    check(wet == 0, "trees up through the road", wet);
}
}

int main(int argc, char** argv) {
    timetable();
    crews();
    Bench b;
    if (wants(argc, argv, "cost")) {
        void (*const all[])(NyDetail&) = { runway, marsh, fences, apron, terminal, tower, hangars, sheds, parking };
        const char* const name[] = { "runway", "marsh", "fences", "apron", "terminal", "tower", "hangars", "sheds", "parking" };
        for (int i = 0; i < 9; ++i) {
            NyDetail e; all[i](e);
            std::printf("%s: %zu solids, ", name[i], e.solids.size()); nyCheck(e);
            std::map<int, size_t> by;
            for (const NyPart& p : e.parts) { by[(int)p.range] += p.tris(); if (nyCheck({ p }, false).twisted) for (int k = 0;
                k <= (int)NySkin::Count; ++k) { const SimpleMeshData& m = k < (int)NySkin::Count ? p.skin[k] : p.glow;
                for (size_t q = 0; q + 2 < m.idx.size(); q += 3) { const SimpleVertex &A = m.verts[m.idx[q]], &B = m.verts[m.idx[q + 1]],
                &C = m.verts[m.idx[q + 2]]; if (dot(cross(B.pos - A.pos, C.pos - A.pos),
                A.nrm) < 0) std::printf("   turned: skin %d at %.2f %.2f %.2f\n", k, A.pos.x, A.pos.y, A.pos.z); } } }
            for (const NyPart& p : e.parts) { Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f); p.bounds(lo, hi);
                const float dx = std::max({ lo.x - 2946, 2946 - hi.x, 0.0f }), dz = std::max({ lo.z - 1788, 1788 - hi.z, 0.0f });
                if (p.range > 0 && dx * dx + dz * dz < p.range * p.range && p.tris() > 900) std::printf("   near: range %.0f, %zu, x %.0f..%.0f z %.0f..%.0f\n", p.range, p.tris(), lo.x, hi.x, lo.z, hi.z); }
            for (const auto& r : by) std::printf("   range %d: %zu\n", r.first, r.second);
        }
    }
    Budget field;
    field.solids = 380; field.always = 110000; field.near_ = 60000; field.whole = 420000;
    const NyDetail d = audit(b, "airfield", airfield, field);
    lowGround(d);
    Budget steel;
    steel.solids = 120; steel.always = 90000; steel.whole = 330000;
    const NyDetail s = audit(b, "bridge", bridge, steel);
    check(s.solids.size() <= 120, "solids of the whole bridge", (double)s.solids.size());
    roadClear(b, s);
    {
        const float f = .15f;                                        // the floor of the terminal
        const Vec3 lo(2880, -2, 1752), hi(3110, 24, 1842), street(2990, .02f, 1763);
        walk(b, d, "through the terminal", lo, hi, street, { { 2990, f, 1784 }, { 2992, f, 1799 }, { 2980, f, 1806 }, { 2920, f, 1807 },
            { 3070, f, 1807 }, { 2950, f, 1780 }, { 3040, f, 1780 }, { 3042, f, 1800 }, { 2908, 0, 1816 }, { 2987, 0, 1816 }, { 3066, 0, 1816 } });
        walk(b, d, "up to the roof", lo, hi, street, { { 3003, f, 1799 }, { 3014.5f, 5.6f, 1799 }, { 3014.5f, 5.62f, 1806 }, { 2945, 5.62f, 1808 },
            { 3035, 5.62f, 1808 } });
        walk(b, d, "along the pavement", Vec3(2480, -2, 1752), Vec3(2720, 6, 1770), Vec3(2500, .02f, 1759), { { 2700, .02f, 1759 } });
        walk(b, d, "in by the works gate to the hangar", Vec3(2630, -2, 1752), Vec3(2760, 24, 1880), Vec3(2700, .02f, 1759),
            { { 2700, 0, 1770 }, { 2672, .04f, 1806 }, { 2664, .04f, 1777 }, { 2722, .03f, 1788 }, { 2700, 0, 1850 } });
        walk(b, d, "the tower's cab and its balcony", Vec3(3085, 10, 1780), Vec3(3115, 24, 1806), Vec3(3100, kCabY, 1790.8f),
            { { 3101.2f, kCabY, 1792 }, { 3100, kCabY, 1788 }, { 3104, kCabY, 1788 } });
        walk(b, s, "under the vaults", Vec3(1896, -2, 1222), Vec3(1980, 6, 1258), Vec3(1912, .02f, 1227), { { 1912, .02f, 1253 } });
        NyWalker isle(b.city, s, Vec3(1396, -6, 1196), Vec3(1556, 30, 1276));
        isle.landX = -1e9f;
        isle.flood(Vec3(1446, .6f, 1203.8f));
        int missed = 0;
        for (const Vec3& t : { Vec3(1470, 1.9f, 1227), Vec3(1476, 1.9f, 1217), Vec3(1531, 1.9f, 1257) }) if (!isle.reached(t)) { ++missed;
            std::printf("        not reached on the islet: %.0f %.0f\n", t.x, t.z); }
        check(missed == 0, "ashore on the islet, into the ruin, to the light", missed);
    }
    Motion m;
    m.from = 3000; m.seconds = (float)kAirDay + 10; m.topSpeed = 110; m.topPull = 420; m.drawn = 90000; m.low = -1.5f;
    motion("aeroplanes and crew", planes, m);

    struct Shot { const char* word; Vec3 eye, to; float fov; double t; bool steel; };
    const Shot shots[] = {
        { "front", { 2958, 1.7f, 1757 }, { 2996, 6, 1776 }, 70, 5000, false }, { "hall", { 2968, 1.9f, 1777 }, { 2990, 4.4f, 1796 }, 78, 5000,
            false }, { "hall2", { 3015, 1.9f, 1793 }, { 2975, 4.2f, 1778 }, 78, 5000, false },
        { "lounge", { 2972, 1.85f, 1804 }, { 3000, 1.7f, 1811 }, 74, 5000, false }, { "cafe", { 2957, 1.85f, 1781 }, { 2938, 1.6f, 1795 }, 74, 5000,
            false }, { "claim", { 3023, 1.85f, 1780 }, { 3040, 1.0f, 1793 }, 74, 5000, false },
        { "stair", { 3001.6f, 1.85f, 1797.5f }, { 3012, 4, 1800 }, 78, 5000, false }, { "roof", { 2950, 7.3f, 1806 }, { 3000, 5, 1850 }, 74, 5000,
            false }, { "apron", { 3110, 9, 1868 }, { 2970, 2, 1822 }, 62, 5000, false },
        { "stand", { 2990, 1.7f, 1846 }, { 2968, 2.5f, 1836 }, 72, 5000, false }, { "above", { 2700, 120, 1640 }, { 2960, 0, 1870 }, 64, 5000,
            false }, { "tower", { 3078, 1.7f, 1830 }, { 3100, 13, 1792 }, 66, 5000, false },
        { "cab", { 3098, 20.7f, 1791 }, { 3080, 14, 1860 }, 78, 5000, false }, { "hangar", { 2676, 1.7f, 1808 }, { 2670, 2.6f, 1785 }, 82, 5000,
            false }, { "sheds", { 2690, 5, 1840 }, { 2730, 3, 1788 }, 70, 5000, false },
        { "runway", { 3560, 3, 1945 }, { 3300, 0, 1945 }, 60, 5000, false }, { "marsh", { 3700, 6, 1900 }, { 3850, 1, 1950 }, 66, 5000, false },
            { "west", { 2505, 3, 1830 }, { 2560, 6, 1790 }, 72, 5000, false }, { "club", { 3262, 1.7f, 1800 }, { 3246, 2, 1784 }, 72, 5000, false },
        { "river", { 1330, 2.5f, 1020 }, { 1480, 30, 1240 }, 84, 5000, true }, { "span", { 1150, 60, 900 }, { 1400, 20, 1240 }, 76, 5000, true },
            { "road", { 1000, 0, 1236 }, { 1060, 0, 1238 }, 74, 5000, true }, { "portal", { 822, 0, 1236 }, { 860, 0, 1240 }, 72, 5000, true },
        { "vault", { 1912, 1.7f, 1222 }, { 1916, 3, 1240 }, 78, 5000, true }, { "islet", { 1440, 9, 1180 }, { 1490, 5, 1225 }, 74, 5000, true },
            { "ruin", { 1478, 3.6f, 1227.6f }, { 1470, 7, 1212 }, 80, 5000, true }, { "pier", { 1862, 4, 1205 }, { 1888, 14, 1240 }, 84, 5000, true },
    };
    for (Shot k : shots) {
        if (!wants(argc, argv, k.word)) continue;
        if (k.eye.y == 0) { k.eye.y = deckY(k.eye.x) + 1.7f; k.to.y = deckY(k.to.x) + 8; }
        NyDetail all = k.steel ? s : d;
        if (!k.steel) addRide(all, planes, k.t, 12);
        else for (float x = 800; x < 1990; x += 5) nymesh::block(all.parts[0].of(NySkin::Pavement),
            Vec3(x + 2.5f, .5f * (deckY(x) + deckY(x + 5)) - .5f, kBridgeZ), Vec3(2.5f, .5f * (deckY(x + 5) - deckY(x)), 0), Vec3(0, .5f, 0),
            Vec3(0, 0, 8.6f), Vec3(.2f, .2f, .21f));
        picture(b, all, (std::string("air_") + k.word).c_str(), k.eye, k.to, k.fov);
    }
    // The aeroplanes near by, each where the timetable has it.
    for (int i = 0; i < kPlanes; ++i) {
        const std::string word = "plane" + std::to_string(i);
        if (!wants(argc, argv, word.c_str())) continue;
        double t = 5000;
        for (; t < 5000 + kAirDay; t += .5) { const PlaneAt a = plane(t, i);
            if (i >= kLiners ? a.pos.y < 1 || i == 6 : a.phase == AirPhase::Climb && a.pos.y > 12) break; }
        const PlaneAt a = plane(t, i);
        const float r = shapeOf(a.kind).nose - shapeOf(a.kind).tail;
        NyDetail one;
        addRide(one, planes, t, 12);
        picture(b, one, ("air_" + word).c_str(), a.pos + Vec3(-.75f * r, .30f * r, -.80f * r), a.pos + Vec3(0, shapeOf(a.kind).axle, 0), 58);
    }
    return done();
}
