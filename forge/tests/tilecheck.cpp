// forge\build.bat tests && build\forge\forge_test_tilecheck.exe [-v]
//
// Every check of core/tilecheck.h gets a texture made to fail it and one made to
// pass. All are cut from the same even plaster with one thing done to it, so a
// line that goes red names the thing done. -v prints all reports.
#include "../core/tilecheck.h"

static int failures = 0;
static bool verbose = false;
static void check(bool ok, const char* label, const std::string& detail = "") {
    printf("  [%s] %s%s%s\n", ok ? " ok " : "FAIL", label, ok || detail.empty() ? "" : "\n         ", ok ? "" : detail.c_str());
    if (!ok) ++failures;
}

typedef std::function<void(float u, float v, Swatch::Px&)> Touch;
static float grain(float u, float v, int cells, int z) { return .5f + .5f * noiseTile(Vec3(u * cells, v * cells, z + .37f), cells); }     // 0..1, most of it near the middle
static float smooth(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }

// An even wall: two sizes of grain in height, colour and roughness, nothing larger.
static TileMaps made(const Touch& touch = nullptr, int size = 256, float metres = 1.f) {
    TileRecipe r{ "test", metres, size, [=](int n, int) {
        Swatch sw;
        sw.begin(metres, metres, metres / n);
        sw.field([&](float x, float y, Swatch::Px& p) {
            const float u = x / metres, v = y / metres, a = grain(u, v, 24, 1), b = grain(u, v, 96, 2);
            p.h = metres * (.0032f * a + .0012f * b);
            p.c = Vec3(.52f, .50f, .46f) * (1 + .32f * (a - .5f) + .20f * (b - .5f));
            p.r = .72f + .28f * (b - .5f);
            if (touch) touch(u, v, p);
        });
        sw.finish(metres * .01f);
        return sw;
    } };
    TileMaps m;
    std::string error;
    if (!bakeTile(r, size, 1, m, error)) { printf("bake: %s\n", error.c_str()); ++failures; }
    return m;
}

struct Run { Report report; TileFindings found; };
static Run run(const TileMaps& m, TileCheckInfo info = {}) {
    Run r;
    checkTile(r.report, m, info, &r.found);
    if (verbose) { for (const CheckLine& l : r.report.lines) printf("      %-4s %-7s %s\n", Report::levelName(l.level), l.name.c_str(), l.text.c_str()); printf("\n"); }
    return r;
}
static const CheckLine* line(const Run& r, const char* name) {
    for (const CheckLine& l : r.report.lines) if (l.name == name) return &l;
    return nullptr;
}
static void expect(const Run& r, const char* name, int level, const char* label) {
    const CheckLine* l = line(r, name);
    check(l && l->level == level, label, !l ? "no such line" : std::string("wanted ") + Report::levelName(level) + ", got " + Report::levelName(l->level) + ": " + l->text);
}
static void expectBad(const Run& r, const char* name, const char* label) {     // warn or FAIL
    const CheckLine* l = line(r, name);
    check(l && l->level >= kWarn, label, l ? l->text : "no such line");
}

// 4 x 4 (or n x n) plates with a joint; `at` moves the joints off the edge of the tile.
static Touch plates(float at, int across = 4) {
    return [=](float u, float v, Swatch::Px& p) {
        auto near4 = [&](float t) { const float f = (t + at) * across; return std::fabs(f - std::floor(f + .5f)) / across; };
        const float joint = smooth(.008f, .005f, std::min(near4(u), near4(v)));
        p.h -= .004f * joint;
        p.c = p.c * (1 - .45f * joint);
    };
}

int main(int argc, char** argv) {
    verbose = argc > 1 && !strcmp(argv[1], "-v");
    TileCheckInfo measured;
    const TileMaps even = made(nullptr, 512);

    printf("an even plaster\n");
    {
        TileCheckInfo info;
        info.game = &even; info.wall = .5; info.cpu = .5;
        const Run r = run(even, info);
        for (const CheckLine& l : r.report.lines) check(l.level == kOk || l.name == "metal", l.name.c_str(), l.text);
        check(r.report.lines.size() == 11, "all eleven lines are there");
        const Run again = run(even, info);
        bool same = again.report.lines.size() == r.report.lines.size();
        for (size_t i = 0; same && i < r.report.lines.size(); ++i) same = again.report.lines[i].text == r.report.lines[i].text;
        check(same, "the same maps give the same words");
        const Image lit = litFromMaps(even);
        int worst = 0;
        for (size_t i = 0; i < lit.px.size(); ++i) worst = std::max(worst, std::abs((int)lit.px[i] - even.lit.px[i]));
        check(worst <= 2, "the picture lit from the maps is the one the bake lights", std::to_string(worst));
    }

    printf("seam\n");
    expect(run(made([](float u, float, Swatch::Px& p) { p.c = p.c * (1 + .05f * u); })), "seam", kFail, "colour drifts 5% from left to right");
    expect(run(made([](float, float v, Swatch::Px& p) { p.r += .05f * v; })), "seam", kFail, "roughness drifts from top to bottom");
    expect(run(made([](float u, float, Swatch::Px& p) { p.h += .003f * u; })), "seam", kFail, "3 mm step of height across the edge");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.h += .0025f * noise(Vec3(u * 9.5f, v * 9, 3)); })), "seam", kFail, "noise that does not come back to its start");
    expect(run(made(plates(0))), "seam", kOk, "joints that lie on the edge");
    expect(run(made(plates(.125f))), "seam", kOk, "joints inside");
    expect(run(made([](float u, float v, Swatch::Px& p) { const float e = std::min(std::min(u, 1 - u), std::min(v, 1 - v)); p.h -= .4f * std::max(0.f, .01f - e); })), "seam", kOk, "a bevelled plate: the valley at the edge is no seam");

    printf("repeat\n");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.c = p.c * (1 + 1.f * (grain(u, v, 3, 7) - .5f)); })), "repeat", kFail, "soft clouds as wide as a third of the tile");
    {
        const float su = .97f, sv = .40f;       // across the edge on purpose
        const Run r = run(made([=](float u, float v, Swatch::Px& p) {
            float du = std::fabs(u - su), dv = std::fabs(v - sv);
            du = std::min(du, 1 - du); dv = std::min(dv, 1 - dv);
            p.c = p.c * (1 - .6f * smooth(.035f, .02f, std::sqrt(du * du + dv * dv)));
        }));
        expect(r, "repeat", kFail, "one stain on an even wall");
        float du = 1, dv = 1;
        if (!r.found.spots.empty()) { du = std::fabs(r.found.spots[0].u - su); du = std::min(du, 1 - du); dv = std::fabs(r.found.spots[0].v - sv); }
        check(du < .06f && dv < .06f, "the stain is where the check points");
    }
    expectBad(run(made([](float u, float v, Swatch::Px& p) {
        const float path = .5f + .06f * std::sin(u * 9) + .03f * std::sin(u * 23), on = smooth(.006f, .003f, std::fabs(v - path)) * smooth(.2f, .25f, u) * smooth(.7f, .6f, u);
        p.c = p.c * (1 - .6f * on); p.h -= .003f * on;
    })), "repeat", "one crack");
    expect(run(made(plates(0))), "repeat", kOk, "sixteen plates, each like the others");
    expect(run(made(plates(.1f, 3))), "repeat", kOk, "nine plates: thirds do not fall on a grid of 64");
    {
        const Touch trench = [](float, float v, Swatch::Px& p) { p.c = p.c * (1 - .4f * smooth(.13f, .11f, std::fabs(v - .4f))); };
        const Touch cracked = [=](float u, float v, Swatch::Px& p) {
            trench(u, v, p);
            const float path = .75f + .03f * std::sin(u * 21), on = smooth(.006f, .003f, std::fabs(v - path)) * smooth(.3f, .33f, u) * smooth(.6f, .57f, u);
            p.c = p.c * (1 - .6f * on); p.h -= .003f * on;
        };
        TileCheckInfo info;
        expect(run(made(trench), info), "repeat", kFail, "a trench on every tile of a square");
        info.strip = true;
        expect(run(made(trench), info), "repeat", kOk, "the same trench laid once, along a street");
        expectBad(run(made(cracked), info), "repeat", "a crack beside it comes back along the street");
    }
    {
        const Touch cloud = [](float u, float v, Swatch::Px& p) { p.c = p.c * (1 + .6f * (grain(u, v, 4, 7) - .5f)); };
        const float small = run(made(cloud, 256)).found.repeat, big = run(made(cloud, 1024)).found.repeat;
        check(std::fabs(small - big) < .15f * big, "the number does not depend on the size of the map", std::to_string(small) + " at 256, " + std::to_string(big) + " at 1024");
    }
    {
        TileCheckInfo info;
        info.panel = true;
        const Run r = run(made([](float u, float, Swatch::Px& p) { p.c = p.c * (.6f + .6f * u); }), info);
        expect(r, "repeat", kNA, "a door does not repeat");
        expect(r, "seam", kNA, "a door has edges, not seams");
    }

    printf("albedo\n");
    expect(run(made([](float, float, Swatch::Px& p) { p.c = p.c * .15f; })), "albedo", kFail, "blacker than coal");
    expect(run(made([](float, float, Swatch::Px& p) { p.c = p.c * .5f + Vec3(.72f, .72f, .72f); })), "albedo", kFail, "whiter than snow");
    expect(run(made([](float u, float v, Swatch::Px& p) { if (grain(u, v, 24, 9) > .62f) p.c = p.c * .1f; })), "albedo", kWarn, "black holes here and there");
    expect(run(made([](float, float, Swatch::Px& p) { p.c = p.c * .45f; })), "albedo", kOk, "dark as asphalt");

    printf("metal\n");
    expect(run(even), "metal", kNA, "plaster has none");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.m = grain(u, v, 24, 9) > .5f ? 1.f : 0.f; })), "metal", kOk, "paint worn down to the metal");
    expect(run(made([](float, float, Swatch::Px& p) { p.m = .5f; })), "metal", kWarn, "half a metal");
    expect(run(made([](float, float, Swatch::Px& p) { p.m = 1; p.c = p.c * .4f; })), "metal", kWarn, "black metal");
    expect(run(made([](float u, float, Swatch::Px& p) { p.m = u < .012f ? 1.f : 0.f; if (u < .012f) p.c = p.c * .4f; })), "metal", kOk, "a dirty rivet or two");
    expect(run(made([](float, float, Swatch::Px& p) { p.m = 1; })), "albedo", kNA, "metals have a reflectance, not an albedo");

    printf("rough\n");
    expect(run(made([](float, float, Swatch::Px& p) { p.r = .02f; })), "rough", kFail, "a mirror");
    expect(run(made([](float, float, Swatch::Px& p) { p.r = .7f; })), "rough", kWarn, "one number everywhere");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.r = grain(u, v, 24, 9) > .62f ? .03f : p.r; })), "rough", kWarn, "mirror-like specks");
    expect(run(made([](float, float, Swatch::Px& p) { p.r -= .35f; })), "rough", kOk, "polished stone");

    printf("maps\n");
    expect(run(made([](float, float, Swatch::Px& p) { p.c = Vec3(.5f, .5f, .5f); p.r = .7f; })), "maps", kFail, "nothing in colour and roughness");
    expect(run(made([](float, float, Swatch::Px& p) { p.c = Vec3(.5f, .5f, .5f); })), "maps", kWarn, "nothing in colour");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.c = p.c * (grain(u, v, 24, 9) > .55f ? 5.f : 1.f); })), "maps", kFail, "burnt out colour");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.r += grain(u, v, 24, 9) > .6f ? .5f : 0.f; })), "maps", kWarn, "roughness cut off at 1");
    {
        TileMaps broken = even;
        broken.roughness = Image(256, 256, 1);
        expect(run(broken), "maps", kFail, "a map of another size");
    }

    printf("relief\n");
    expect(run(made([](float, float, Swatch::Px& p) { p.h = 0; })), "relief", kWarn, "no relief");
    expect(run(made([](float, float, Swatch::Px& p) { p.h *= .08f; })), "relief", kWarn, "hardly any relief");
    expect(run(made([](float, float, Swatch::Px& p) { p.h *= 60; })), "relief", kFail, "cliffs");
    {
        TileMaps green = even, inside = even;
        for (size_t i = 0; i < green.normal.px.size(); i += 3) {
            green.normal.px[i+1] = 255 - green.normal.px[i+1];
            for (int c = 0; c < 2; ++c) inside.normal.px[i+c] = 255 - inside.normal.px[i+c];
        }
        expect(run(green), "relief", kFail, "green channel flipped (OpenGL instead of DirectX)");
        expect(run(inside), "relief", kFail, "inside out: bumps where the occlusion has hollows");
    }
    expect(run(made(plates(0))), "relief", kOk, "plates with joints 4 mm deep");
    {
        const Image& h = run(made(plates(.125f))).found.height;
        check(h.w == 256 && h.at(32, 64)[0] + 40 < h.at(64, 64)[0], "the height picture has the joints low");
    }

    printf("detail\n");
    {
        TileCheckInfo info;
        info.metres = 2;
        expect(run(made(nullptr, 512, 2), info), "detail", kWarn, "2 m on 512 texels");
        expect(run(made(nullptr, 1024, 2), info), "detail", kOk, "2 m on 1024 texels");
        const Touch soft = [](float u, float v, Swatch::Px& p) { const float a = grain(u, v, 8, 1); p.h = .008f * a; p.c = Vec3(.5f, .5f, .5f) * (1 + .2f * a); p.r = .7f + .1f * a; };
        expect(run(made(soft, 1024)), "detail", kWarn, "1024 texels with nothing small in them");
    }

    printf("mips\n");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.h *= 8; p.r = .15f + .05f * grain(u, v, 24, 3); })), "mips", kWarn, "polished bumps: shine from afar");
    expect(run(made([](float u, float v, Swatch::Px& p) { p.c = Vec3(.5f, .5f, .5f) * (1 + .3f * (hf((int)(u * 512), (int)(v * 512), 3) - .5f)); }, 512)), "mips", kWarn, "salt and pepper: one flat colour from afar");
    expect(run(made([](float, float, Swatch::Px& p) { p.h *= 4; p.r = std::min(1.f, p.r + .2f); })), "mips", kOk, "rough bumps");

    printf("drift\n");
    {
        TileCheckInfo info;
        info.game = &even;
        expect(run(made([](float, float, Swatch::Px& p) { p.c = p.c * .7f; }), info), "drift", kFail, "a third darker");
        expect(run(made([](float, float, Swatch::Px& p) { p.c = p.c * .90f; }), info), "drift", kWarn, "a tenth darker");
        expect(run(made([](float u, float v, Swatch::Px& p) { p.c = p.c * (1 + .1f * (grain(u, v, 48, 5) - .5f)); }), info), "drift", kOk, "another grain, the same mean");
        expect(run(even), "drift", kNA, "a new material");
    }

    printf("time\n");
    {
        auto timed = [&](double wall, double cpu) { TileCheckInfo info; info.wall = wall; info.cpu = cpu; return run(even, info); };
        const double threads = forge::threadCount();
        expect(timed(3.5, 3.5 * threads), "time", kFail, "3.5 s with every core busy");
        expect(timed(2.5, 2.5 * threads), "time", kWarn, "2.5 s");
        expect(timed(6, .8 * threads), "time", kOk, "6 s on the clock, but the machine was busy with other work");
        expect(timed(6, -1), "time", kFail, "6 s, processor time unknown");
        expect(run(even), "time", kNA, "maps read from disk");
    }

    printf(failures ? "\n%d FAILED\n" : "\nall checks behave\n", failures);
    return failures ? 1 : 0;
}
