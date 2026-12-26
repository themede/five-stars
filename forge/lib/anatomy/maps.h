// maps.h - the skin of the new people: colour, relief and shine at a point of the body.
// Owner: the session "anat-textures". How it works, sources of the numbers: docs/anatomy/maps.md.
//
//   maps::Skin s(body, tone, maps::Way::Mix);   everything about one person's skin
//   s.at(p, n, step, out)                       colour, gradient of the relief, roughness, shine at p
//
// Everything hangs on the marks of the body or on the place in space, never on an unwrap or on pixels,
// so it survives a change of skull, face or unwrap. There is no light and no hair in the colour.
#pragma once
#include "anatomy.h"
#include "face.h"
#include "../../../src/render/Png.h"
#include <filesystem>
namespace anat { namespace maps {
constexpr float mm = .001f;
inline float step01(float a, float b, float x) { return face::step01(a, b, x); }
// The project folder, with a slash: a recipe runs in its own output folder, the viewer in the root.
inline std::string root() { std::error_code e; std::string up; for (int i = 0; i < 8; ++i, up += "../") if (std::filesystem::exists(up + "forge/lib/portrait", e) && std::filesystem::exists(up + "assets/character", e)) return up; return ""; }
inline Vec3 exp3(const Vec3& v) { return Vec3(std::exp(v.x), std::exp(v.y), std::exp(v.z)); }

// Which way the maps are made: the variants shown to the user on 25 December 2026.
enum class Way { Ours, Scan, Photo, Mix };

// The two pigments decide the colour of any skin. Amounts are relative: 0 none.
struct Tone {
    float melanin = .22f, blood = .50f, freckles = 0, moles = 1, ruddy = 1, oil = 1, beard = 0;   // beard: roots seen through shaven skin
    uint32_t seed = 1;
    static Tone of(bool female, bool dark) {
        Tone t; t.melanin = female ? .23f : .37f; t.blood = female ? .42f : .46f; t.freckles = female ? .40f : .08f; t.ruddy = female ? .62f : .70f; t.oil = female ? .85f : 1.f; t.beard = female ? 0.f : .8f; t.seed = female ? 7 : 3;
        if (dark) { t.melanin = female ? 1.05f : 1.30f; t.blood = .36f; t.freckles = .05f; t.ruddy = .50f; t.oil = 1.2f; t.beard *= .6f; }
        return t;
    }
};
// Colour of flesh without pigment, and how much red, green and blue each pigment takes per unit.
// Chosen by eye so that .2/.5 is fair and 1.3/.36 deep brown; the order of the numbers (melanin takes
// blue most, blood takes green most) is that of the published absorption curves.
inline Vec3 pigment(float melanin, float blood, float stale) {
    const Vec3 flesh(.80f, .625f, .475f), M(.86f, 1.13f, 1.44f), H(.09f, .96f, .92f), V(.50f, .68f, .42f);
    return flesh*exp3(M*-std::max(0.f, melanin) + H*-std::max(0.f, blood) + V*-std::max(0.f, stale));
}
struct Sample {
    Vec3 colour;            // linear reflectance
    Vec3 grad;              // slope of the relief along the skin, metres per metre
    float rough = .5f, shine = 1, cavity = 0, thin = 0, fuzz = 1;      // shine: factor on the 2.8 % of skin; cavity 0 .. 1; thin: light passes through
};

// ------------------------------------------------------------ patterns in space ---
struct Cell { float d1 = 9, d2 = 9; uint32_t id = 0; Vec3 to; };
inline Cell cells(const Vec3& p, int salt) {
    const int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z); Cell c;
    for (int k = z-1; k <= z+1; ++k) for (int j = y-1; j <= y+1; ++j) for (int i = x-1; i <= x+1; ++i) {
        const uint32_t h = hsh(i + salt*131, j - salt*57, k + salt*29); const Vec3 q(i + .1f + .8f*(h & 1023)/1023.f, j + .1f + .8f*((h >> 10) & 1023)/1023.f, k + .1f + .8f*((h >> 20) & 1023)/1023.f);
        const float d = lengthSq(q - p); if (d < c.d1) { c.d2 = c.d1; c.d1 = d; c.id = hsh(i - salt, j + 7*salt, k + 911); c.to = q - p; } else if (d < c.d2) c.d2 = d; }
    c.d1 = std::sqrt(c.d1); c.d2 = std::sqrt(c.d2); return c;
}
inline float rnd(uint32_t id, int k) { return ((id >> (k*8)) & 255)/255.f; }

#include "maps_scan.inl"
#include "maps_photo.inl"
#include "maps_body.inl"
#include "maps_skin.inl"
}} // namespace anat::maps
