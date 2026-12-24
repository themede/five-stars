// forge\build.bat tests && build\forge\forge_test_tile.exe
#include "../core/tile.h"
#include "../../src/render/Surface.h"
#include "../../src/render/Png.h"
#include <direct.h>
#include <limits>
#include <process.h>

static int failures = 0;
static void check(bool ok, const char* label) {
    printf("  [%s] %s\n", ok ? " ok " : "FAIL", label);
    if (!ok) ++failures;
}

// A sinusoid gives known derivatives on both sides of the two wrap seams.
static Swatch wave(int n, int seed) {
    Swatch sw;
    sw.begin(2.f, 2.f, 2.f / n);
    sw.field([=](float x, float y, Swatch::Px& p) {
        p.h = .05f * std::sin(2*kPi*x) - .03f * std::sin(4*kPi*y);
        p.c = Vec3(.25f, .5f, hf(seed, 2, 3));
        p.r = .75f;
    });
    sw.finish(.1f);
    return sw;
}

static void checkNormals(const Image& normal) {
    bool matches = true;
    for (int j = 0; j < normal.h; ++j) for (int i = 0; i < normal.w; ++i) {
        const float x = (i + .5f) * 2.f / normal.w, y = (j + .5f) * 2.f / normal.h;
        const Vec3 want = normalize(Vec3(-.1f*kPi*std::cos(2*kPi*x), .12f*kPi*std::cos(4*kPi*y), 1.f));
        const uint8_t* p = normal.at(i,j);
        const Vec3 got = Vec3(p[0], p[1], p[2]) * (2.f / 255) - Vec3(1,1,1);
        if (length(got - want) > .011f) matches = false;
    }
    check(matches, "unit normals from metre slopes, including both wrap seams");
}

static bool roundTrip(const std::string& path, const Image& src) {
    PngImage decoded;
    std::string error;
    if (!loadPng(path, decoded, error) || decoded.width != src.w ||
        decoded.height != src.h || decoded.srcChannels != src.ch) return false;
    for (int i = 0; i < src.w * src.h; ++i) for (int c = 0; c < src.ch; ++c)
        if (decoded.rgba[4*i + c] != src.px[src.ch*i + c]) return false;
    return true;
}

int main() {
    const TileRecipe recipe{ "wave", 2.f, 128, wave };
    TileMaps maps, other;
    std::string error;
    if (!bakeTile(recipe, 128, 1, maps, error)) {
        fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    checkNormals(maps.normal);
    check(maps.color.px[0] == 64 && maps.color.px[1] == 128 && maps.roughness.px[0] == 191,
          "sRGB colour and linear roughness are stored directly");
    const auto range = std::minmax_element(maps.occlusion.px.begin(), maps.occlusion.px.end());
    check(*range.first < 245 && *range.second == 255, "height field generates cavity occlusion");
    check(bakeTile(recipe, 128, 1, other, error) && maps.color.px == other.color.px &&
          maps.normal.px == other.normal.px && maps.occlusion.px == other.occlusion.px,
          "reproducible bake");
    check(bakeTile(recipe, 256, 2, other, error) && other.color.px[2] != maps.color.px[2],
          "seed and resolution reach the builder");
    checkNormals(other.normal);
    // Ripples four texels long: how much of their slope is left in the map.
    TileRecipe ripple = recipe;
    ripple.build = [](int n, int) {
        Swatch sw;
        sw.begin(2.f, 2.f, 2.f/n);
        sw.field([=](float x, float, Swatch::Px& p) { p.h = .0005f * std::sin(2*kPi*x*n/8); p.c = Vec3(.2f + .02f*x, .5f, .5f); });
        sw.finish(.01f);
        return sw;
    };
    if (bakeTile(ripple, 256, 1, other, error)) {
        double steep = 0;
        for (int x = 0; x < 256; ++x) steep += std::fabs(other.normal.at(x, 9)[0]/127.5 - 1)/256;
        const double slope = .0005*kPi*256/4*std::sqrt(.5), kept = steep/(slope/std::sqrt(1 + slope*slope));
        printf("         slope kept %.2f\n", kept);
        check(kept > .80 && kept < 1, "ripples four texels long keep their slope");
        // Red climbs by 10 of 255 across the tile. Averaged over 8 x 8 texels it
        // must follow the ramp, not a staircase of whole numbers.
        double worst = 0;
        for (int b = 0; b < 32; ++b) {
            double got = 0;
            for (int k = 0; k < 64; ++k) got += other.color.at(b*8 + k%8, 40 + k/8)[0]/64.;
            worst = std::max(worst, std::fabs(got - 255*(.2 + .02*(b + .5)*8*2/256)));
        }
        printf("         ramp off by %.3f of 255\n", worst);
        check(worst < .12, "slow gradients have no steps");
    } else check(false, error.c_str());
    // A plate 3 cm thick with an upright edge on one side and a bevel of 45
    // degrees, 4 cm wide, on the other: the edge leaves no line, the bevel stays.
    TileRecipe plate = recipe;
    plate.build = [](int n, int) {
        Swatch sw;
        sw.begin(2.f, 2.f, 2.f/n);
        sw.field([](float x, float, Swatch::Px& p) { p.h = x < .5f ? 0 : std::min(.04f, std::max(0.f, 1.5f - x)); p.c = Vec3(.5f,.5f,.5f); });
        sw.finish(.05f);
        return sw;
    };
    check(bakeTile(plate, 256, 1, other, error) && std::abs(other.normal.at(63,9)[0] - 128) < 2 &&
          std::abs(other.normal.at(64,9)[0] - 128) < 2 && std::abs(other.normal.at(66,9)[0] - 128) < 2 &&
          std::abs(other.normal.at(189,9)[0] - 218) < 4 && other.occlusion.at(63,9)[0] < 215,
          "a cliff leaves no line in the normals, a bevel does");
    // A constant that lies between two steps of 8 bits is one number everywhere.
    TileRecipe blank = recipe;
    blank.build = [](int n, int) {
        Swatch sw;
        sw.begin(2.f, 2.f, 2.f/n);
        sw.field([](float, float, Swatch::Px& p) { p.c = Vec3(.3037f, .5021f, .7013f); p.r = .6011f; });
        sw.finish(.05f);
        return sw;
    };
    auto same = [](const Image& m) { for (size_t i = m.ch; i < m.px.size(); ++i) if (m.px[i] != m.px[i - m.ch]) return false; return true; };
    check(bakeTile(blank, 128, 1, other, error) && same(other.color) && same(other.roughness) && same(other.occlusion) && same(other.normal),
          "a plain surface gets no grain");
    check(!bakeTile(recipe, 70, 1, other, error) && !error.empty(), "reject invalid resolution");
    TileRecipe bad = recipe;
    bad.metres = 1.f;
    check(!bakeTile(bad, 128, 1, other, error), "reject wrong physical scale");
    bad = recipe;
    bad.build = [](int n, int seed) {
        Swatch sw = wave(n, seed);
        sw.lv.front().h[0] = std::numeric_limits<float>::quiet_NaN();
        return sw;
    };
    check(!bakeTile(bad, 128, 1, other, error), "reject non-finite heights");

    const std::string dir = "tile_test_" + std::to_string(_getpid());
    if (_mkdir(dir.c_str()) != 0) return 1;
    SurfaceMaps files;
    check(maps.write(dir) && findSurfaceMaps(dir, files, error) && !files.flipGreen &&
          files.metallic.empty(), "engine recognises tile maps and DirectX convention");
    check(roundTrip(files.albedo, maps.color) && roundTrip(files.normal, maps.normal) &&
          roundTrip(files.roughness, maps.roughness) && roundTrip(files.occlusion, maps.occlusion),
          "all exported PNG channels decode byte for byte");
    // Metalness is written only by a material that has some, and taken away again.
    TileRecipe steel = recipe;
    steel.build = [](int n, int seed) {
        Swatch sw = wave(n, seed);
        for (int i = 0; i < n; ++i) sw.lv.front().m[i] = 1;
        return sw;
    };
    SurfaceMaps shiny;
    check(maps.metallic.w == 0 && bakeTile(steel, 128, 1, other, error) && other.metallic.px[5] == 255 &&
          other.metallic.px[128*9] == 0 && other.write(dir) && findSurfaceMaps(dir, shiny, error) &&
          roundTrip(shiny.metallic, other.metallic), "metalness reaches the engine");
    // The bevelled plate, 4 cm thick, with a height map 8 cm deep: the plate is
    // white, the ground half grey, and the game finds the same maps as before.
    plate.depth = .08f;
    SurfaceMaps with;
    check(bakeTile(plate, 256, 1, other, error) && other.height.at(100,9)[0] == 255 && std::abs(other.height.at(9,9)[0] - 128) <= 1 &&
          other.write(dir) && findSurfaceMaps(dir, with, error) && with.albedo == files.albedo && with.normal == files.normal &&
          with.roughness == files.roughness && with.occlusion == files.occlusion && with.metallic.empty() &&
          roundTrip(dir + "\\tile_Height.png", other.height), "a height map is written on request and the game does not mistake it");
    check(maps.write(dir) && findSurfaceMaps(dir, shiny = {}, error) && shiny.metallic.empty() && !roundTrip(dir + "\\tile_Height.png", other.height),
          "a material without metal or depth leaves no such maps");
    for (const auto& path : {files.albedo, files.normal, files.roughness, files.occlusion})
        if (!path.empty()) std::remove(path.c_str());
    _rmdir(dir.c_str());
    return failures ? 1 : 0;
}
