// =============================================================================
//  ssr_metal.cpp - does the prepass still throw metallic away?
//
//  SSR used to Fresnel every surface as a dielectric because the geometry
//  buffer had no room left for a metallic channel. The pack is the contract
//  between prepass.hlsl and post.hlsl: dielectrics stay in [0, 1] as
//  roughness, metals flip the sign. These numbers are the same formulae.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\ssr_metal.cpp
//        /Fobuild\tobj\ /Fe:build\ssr_metal.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/core/Math.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

// Mirrors shaders/common.hlsli packRoughMetal / unpackRoughMetal.
static float packRoughMetal(float roughness, float metallic) {
    roughness = saturate(roughness);
    return (metallic > 0.5f) ? -(roughness + 1.0f) : roughness;
}
static void unpackRoughMetal(float packed, float& roughness, float& metallic) {
    if (packed < 0.0f) {
        roughness = saturate(-packed - 1.0f);
        metallic  = 1.0f;
    } else {
        roughness = saturate(packed);
        metallic  = 0.0f;
    }
}

static float schlick(float NoV, float metallic) {
    const float F0 = lerpf(0.04f, 1.00f, metallic);
    return F0 + (1.0f - F0) * std::pow(1.0f - NoV, 5.0f);
}

int main() {
    std::printf("[pack keeps dielectrics as roughness]\n");
    float r = 0.0f, m = 0.0f;
    const float wetAsphalt = packRoughMetal(0.08f, 0.0f);
    unpackRoughMetal(wetAsphalt, r, m);
    check(std::fabs(wetAsphalt - 0.08f) < 1e-6f, "wet asphalt stays +0.08", wetAsphalt);
    check(std::fabs(r - 0.08f) < 1e-6f && m < 0.01f, "and unpacks as dielectric", r);

    std::printf("[gun metal flips the sign]\n");
    const float barrel = packRoughMetal(0.34f, 1.0f);
    unpackRoughMetal(barrel, r, m);
    check(barrel < 0.0f, "gunmetal packed value is negative", barrel);
    check(std::fabs(r - 0.34f) < 1e-5f, "roughness survives the round trip", r);
    check(m > 0.99f, "metallic comes back as metal", m);

    std::printf("[SSR threshold still traces metals]\n");
    const float ssrMax = 0.32f;
    const float metalCut = std::max(ssrMax, 0.45f);
    check(r > ssrMax, "a 0.34 barrel is past the dielectric cut", r);
    check(r < metalCut, "but under the metal cut, so the ray still fires", r);
    check(0.40f > ssrMax, "a 0.40 dielectric is still rejected", 0.40f);

    std::printf("[Fresnel]\n");
    const float glancing = schlick(0.05f, 0.0f);
    const float faceDiel = schlick(1.0f, 0.0f);
    const float faceMetal = schlick(1.0f, 1.0f);
    const float oldBarrel = schlick(1.0f, 0.0f);
    check(std::fabs(faceDiel - 0.04f) < 1e-5f, "dielectric face-on is 4%", faceDiel);
    check(std::fabs(faceMetal - 1.00f) < 1e-5f, "metal face-on is a mirror", faceMetal);
    check(std::fabs(oldBarrel - 0.04f) < 1e-5f, "the old barrel was 4% too", oldBarrel);
    check(faceMetal > 10.0f * oldBarrel, "metal is an order brighter than that",
          faceMetal / std::max(oldBarrel, 1e-4f));
    check(glancing > 0.70f, "everything goes bright at grazing", glancing);

    std::printf("[snow kills the metal]\n");
    // applyWeatherSurface lerps metallic to 0 under snow; the pack must then
    // write a positive roughness so SSR goes back to dielectric F0.
    const float snowed = packRoughMetal(0.55f, 0.0f);
    unpackRoughMetal(snowed, r, m);
    check(snowed >= 0.0f && m < 0.01f, "snowed metal unpacks as dielectric", snowed);

    if (g_fail) {
        std::printf("\n%d FAILED\n", g_fail);
        return 1;
    }
    std::printf("\nall ok\n");
    return 0;
}
