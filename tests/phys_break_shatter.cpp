// =============================================================================
//  phys_break_shatter.cpp - the shapes things break into.
//
//  Stage F10 of docs/physics/PLAN.md. A pane, a board, a brick: what comes
//  out must be real shapes that add up to what went in, and must look like the
//  material - spokes from the blow in plain glass, crumbs all over in tempered,
//  a web in laminated, a torn end along the grain in wood, chunks in brick.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_shatter.cpp
//       src\phys\Shatter.cpp src\phys\PropDef.cpp src\phys\PhysMaterial.cpp
//       src\phys\Collide.cpp
// =============================================================================
#include <algorithm>
#include <cstdio>
#include <cmath>
#include "../src/phys/Shatter.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// Worst of a set over many blows: the share of the volume and the front area
// missing, and how far any shard is from being closed.
struct Sum { float volume = 0.0f, area = 0.0f, open = 0.0f, drawn = 0.0f; int most = 0, least = 1 << 30; };

static Sum many(const Vec3& half, PhysMat m, float energy, int most = 32, int blows = 200) {
    Sum s;
    const float whole = 8.0f * half.x * half.y * half.z;
    for (int k = 0; k < blows; ++k) {
        ShatterBlow b;
        b.seed = (uint32_t)k * 7919u + 3u;
        const float a = (float)k * 0.618034f, c = (float)k * 0.754878f;
        b.at = Vec3(half.x * (2.0f * (a - std::floor(a)) - 1.0f), half.y * (2.0f * (c - std::floor(c)) - 1.0f), -half.z);
        b.energy = energy * (0.2f + 0.05f * (float)(k % 40));
        b.most = most;
        Shattered o;
        shatterBox(half, m, b, o);
        double vol = 0.0, area = 0.0;
        for (const Shard& h : o.shards) {
            vol += shardMass(h, 1.0f).mass;
            area += h.area;
            Vec3 n;
            float all = 0.0f, tri = 0.0f;
            for (const std::vector<int>& l : h.faces) {
                Vec3 f;
                for (size_t i = 1; i + 1 < l.size(); ++i) f += cross(h.corners[(size_t)l[i]] - h.corners[(size_t)l[0]], h.corners[(size_t)l[i + 1]] - h.corners[(size_t)l[0]]);
                n += f;
                all += length(f);
            }
            s.open = std::max(s.open, length(n) / all);
            std::vector<Vec3> p, q;
            shardTriangles(h, p, q);
            for (size_t i = 0; i + 2 < p.size(); i += 3) tri += length(cross(p[i + 1] - p[i], p[i + 2] - p[i]));
            s.drawn = std::max(s.drawn, std::fabs(tri / all - 1.0f));
        }
        s.volume = std::max(s.volume, (float)std::fabs(vol / whole - 1.0));
        const float f1 = std::max(half.x * half.y, std::max(half.x * half.z, half.y * half.z)) * 4.0f;
        s.area = std::max(s.area, (float)std::fabs(area / f1 - 1.0));
        s.most = std::max(s.most, (int)o.shards.size());
        s.least = std::min(s.least, (int)o.shards.size());
    }
    return s;
}

static void testAddsUp() {
    std::printf("[the pieces are the whole, 200 blows each]\n");
    struct { const char* name; Vec3 half; PhysMat m; float e; bool flat; } t[] = {
        { "a window pane 90 x 110 cm, 4 mm", Vec3(0.45f, 0.55f, 0.002f), PhysMat::Glass, 20.0f, true },
        { "a tempered one", Vec3(0.45f, 0.55f, 0.002f), PhysMat::TemperedGlass, 200.0f, true },
        { "a fence board", Vec3(0.07f, 0.875f, 0.0095f), PhysMat::Plank, 150.0f, true },
        { "a 10 x 10 post", Vec3(0.05f, 0.95f, 0.05f), PhysMat::Wood, 800.0f, true },
        { "a brick", Vec3(0.13f, 0.0375f, 0.06f), PhysMat::Brick, 60.0f, false },
        { "a concrete kerb", Vec3(0.5f, 0.15f, 0.075f), PhysMat::Concrete, 400.0f, false },
    };
    for (const auto& c : t) {
        const Sum s = many(c.half, c.m, c.e);
        std::printf("        %-32s %d to %d pieces\n", c.name, s.least, s.most);
        check(s.volume < 1.0e-3f && (!c.flat || s.area < 1.0e-3f), "  volume and area lost or made, worst share", std::max(s.volume, c.flat ? s.area : 0.0f));
        check(s.open < 1.0e-3f && s.drawn < 1.0e-3f, "  every piece closed, and drawn whole, worst share", std::max(s.open, s.drawn));
        check(s.least >= 2 && s.most <= 36, "  it breaks, and not into dust: most pieces", s.most);
    }
}

static Vec3 middle(const Shard& s) { return shardMass(s, 1.0f).com; }

static void testGlass() {
    std::printf("[glass]\n");
    const Vec3 half(0.45f, 0.55f, 0.002f);
    ShatterBlow b;
    b.at = Vec3(0.12f, -0.2f, 0.0f);
    float prev = 0.0f;
    bool grows = true;
    for (float e : { 0.5f, 5.0f, 50.0f }) {
        float n = 0.0f;
        for (uint32_t s = 1; s <= 20; ++s) { b.seed = s; b.energy = e; Shattered o; shatterBox(half, PhysMat::Glass, b, o); n += (float)o.shards.size() / 20.0f; }
        std::printf("        %5.1f J: %.1f pieces\n", e, n);
        grows &= n > prev;
        prev = n;
    }
    check(grows, "a harder blow makes more pieces", prev);
    float nearA = 0.0f, farA = 0.0f, point = 0.0f;
    int nn = 0, nf = 0;
    for (uint32_t s = 1; s <= 40; ++s) {
        b.seed = s; b.energy = 10.0f;
        Shattered o;
        shatterBox(half, PhysMat::Glass, b, o);
        int touch = 0;
        for (const Shard& h : o.shards) {
            const float d = length(middle(h) - b.at);
            if (d < 0.15f) { nearA += h.area; ++nn; } else if (d > 0.35f) { farA += h.area; ++nf; }
            float c = 1e9f;
            for (const Vec3& v : h.outline) c = std::min(c, lengthXZ(Vec3(v.x - b.at.x, 0.0f, v.y - b.at.y)));
            touch += c < 0.002f ? 1 : 0;
        }
        point += (float)touch / 40.0f;
    }
    check(farA / (float)nf > 5.0f * nearA / (float)nn, "far pieces are bigger than the ones at the hole, times", (farA / (float)nf) / (nearA / (float)nn));
    check(point >= 3.0f, "spokes meet at the blow: pieces that touch it", point);

    Shattered o;
    b.seed = 5; b.energy = 60.0f;
    shatterBox(half, PhysMat::TemperedGlass, b, o);
    float big = 0.0f, mean = 0.0f;
    for (const Shard& h : o.shards) { big = std::max(big, h.area); mean += h.area / (float)o.shards.size(); }
    check(big < 0.06f && big < 2.5f * mean, "tempered: clumps alike all over, the biggest m^2", big);
    check(o.crumb >= 0.008f && o.crumb <= 0.02f, "of crumbs, m", o.crumb);
    check(o.newSurface > 0.5f, "and the crumbs have a lot of surface, m^2", o.newSurface);

    b.laminated = true;
    shatterBox(half, PhysMat::Glass, b, o);
    float len = 0.0f, off = 0.0f;
    for (size_t i = 0; i + 1 < o.web.size(); i += 2) {
        len += length(o.web[i + 1] - o.web[i]);
        for (const Vec3& p : { o.web[i], o.web[i + 1] }) off = std::max(off, std::max(std::fabs(p.x) - half.x, std::fabs(p.y) - half.y));
    }
    check(o.shards.empty() && o.web.size() > 40, "laminated: nothing falls, cracks in the web", (double)o.web.size() / 2.0);
    check(off < 1.0e-4f && len > 4.0f, "all of them on the pane, m of crack", len);
    std::printf("        %.1f J of new surface at 8 J/m^2\n", 8.0f * o.newSurface);
}

static void testWood() {
    std::printf("[a board]\n");
    const Vec3 half(0.07f, 0.875f, 0.0095f);
    ShatterBlow b;
    b.at = Vec3(0.0f, 0.3f, 0.0f);
    float off = 0.0f, thin = 1e9f;
    int sliv = 0, split = 0;
    float ragged = 0.0f;
    for (uint32_t s = 1; s <= 60; ++s) {
        b.seed = s;
        b.energy = s % 2 ? 40.0f : 600.0f;
        Shattered o;
        shatterBox(half, PhysMat::Plank, b, o);
        int whole = 0;
        for (const Shard& h : o.shards) {
            Vec3 lo(1e9f), hi(-1e9f);
            for (const Vec3& c : h.corners) { lo = minV(lo, c); hi = maxV(hi, c); }
            if (h.tiny) { ++sliv; thin = std::min(thin, (hi.y - lo.y) / (hi.x - lo.x)); continue; }
            ++whole;
            // the torn end, whichever it is
            const float e = lo.y > -0.87f ? lo.y : hi.y;
            off = std::max(off, std::fabs(e - 0.3f));
        }
        split += whole > 2 ? 1 : 0;
        // How ragged the break is: corners between the ends.
        float a = 1e9f, z = -1e9f;
        for (const Shard& h : o.shards) for (const Vec3& c : h.outline) if (std::fabs(c.y) < 0.86f) { a = std::min(a, c.y); z = std::max(z, c.y); }
        ragged += (z - a) / 60.0f;
    }
    check(off < 0.12f, "it snaps where it was bent, within m", off);
    check(ragged > 0.03f, "and tears along the grain, m", ragged);
    check(sliv > 20 && thin > 1.5f, "slivers lie along the grain: the fattest, length over width", thin);
    check(split > 3 && split < 40, "some split down the length too, of 60", split);

    // A brick hit on a corner: small stuff there.
    std::printf("[a brick]\n");
    const Vec3 br(0.13f, 0.0375f, 0.06f);
    b.at = Vec3(0.12f, 0.03f, 0.05f);
    b.energy = 200.0f;
    double nearV = 0.0, farV = 0.0;
    int nn = 0, nf = 0;
    for (uint32_t s = 1; s <= 60; ++s) {
        b.seed = s;
        Shattered o;
        shatterBox(br, PhysMat::Brick, b, o);
        for (const Shard& h : o.shards) {
            const float d = length(middle(h) - b.at);
            if (d < 0.08f) { nearV += h.volume; ++nn; } else if (d > 0.14f) { farV += h.volume; ++nf; }
        }
    }
    check(farV / nf > 1.5 * nearV / nn, "chunks far from the blow are bigger, times", (farV / nf) / (nearV / nn));

    Shattered a, c;
    b.seed = 11;
    shatterBox(br, PhysMat::Brick, b, a);
    shatterBox(br, PhysMat::Brick, b, c);
    bool same = a.shards.size() == c.shards.size();
    for (size_t i = 0; same && i < a.shards.size(); ++i)
        for (size_t k = 0; same && k < a.shards[i].corners.size(); ++k) same = lengthSq(a.shards[i].corners[k] - c.shards[i].corners[k]) == 0.0f;
    check(same, "the same blow makes the same pieces, to the bit", (double)a.shards.size());
    shatterBox(Vec3(0.5f, 0.3f, 0.005f), PhysMat::SheetSteel, b, a);
    check(a.shards.empty(), "sheet steel does not shatter", (double)a.shards.size());
}

static void testCrumbs() {
    std::printf("[crumbs to draw a tempered pane with]\n");
    const Vec3 pane(0.4f, 0.5f, 0.002f);
    ShatterBlow b;
    b.energy = 60.0f;
    b.seed = 5;
    Shattered o;
    shatterBox(pane, PhysMat::TemperedGlass, b, o);
    check(o.crumb >= 0.008f && o.crumb <= 0.02f, "a crumb is about three thicknesses, m", o.crumb);
    double area = 0.0, spread = 0.0, off = 0.0;
    size_t n = 0;
    for (const Shard& s : o.shards) {
        std::vector<Crumb> k, far_;
        shardCrumbs(s, o.crumb, 0.0f, k);
        shardCrumbs(s, o.crumb, 1.0f, far_);
        if (k.size() != far_.size()) { check(false, "as many lying about as in the pane", (double)far_.size()); return; }
        n += k.size();
        Vec3 c;
        for (const Vec3& a : s.outline) c += a * (1.0f / (float)s.outline.size());
        float r0 = 0.0f, r1 = 0.0f;
        for (size_t i = 0; i < k.size(); ++i) {
            area += 4.0 * k[i].half.x * k[i].half.y;
            r0 = std::max(r0, length(k[i].at - c));
            r1 = std::max(r1, length(far_[i].at - c));
            off = std::max(off, (double)std::fabs(far_[i].at.z));
        }
        spread = std::max(spread, (double)(r1 / std::max(r0, 1.0e-3f)));
    }
    check(area > 0.65 * 0.8 && area < 0.8, "they fill the pane but for the cracks, m^2 of 0.8", area);
    check(spread > 1.2 && spread < 2.6, "and lie wider than the clump was, times", spread);
    check(off < 0.001, "flat, off the plane by m", off);
    check(n > 2000 && n < 9000, "how many", (double)n);
}

int main() {
    testAddsUp();
    testCrumbs();
    testGlass();
    testWood();
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
