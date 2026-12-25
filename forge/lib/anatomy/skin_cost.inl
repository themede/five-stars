// skin_cost.inl - how much of a person is drawn, by how tall he stands on the
// screen, and what a street of people costs. Part of skin.h.
//
//   levelFor(pixels)        which of the three meshes to draw; hold the last level with `was` so it does not flicker
//   mapsFor(level, hero)    side of the skin maps, body and head
//   costOf(people, screen)  triangles and megabytes of a whole street
//
// Everybody shares one unwrap, so a set of maps serves any number of people: maps are
// counted by SETS, not by people. Near faces need the skin's grain, a figure of 100 pixels does not.
struct Level { float above; int triangles; };               // drawn when the person is taller than `above` pixels
constexpr Level kLevels[3] = { {520, 177664}, {130, 44416}, {0, 11104} };
inline int levelFor(float pixels, int was = -1) {
    int l = 0; while (l < 2 && pixels < kLevels[l].above) ++l;
    if (was >= 0 && was != l) { const float edge = kLevels[std::min(l, was)].above; if (std::abs(l-was) == 1 && std::fabs(pixels-edge) < .12f*edge) return was; }      // a tenth of play at the border
    return l;
}
// Height on the screen of somebody `tall` metres at `away` metres; `field` is the upright angle of view, radians.
inline float pixelsOf(float tall, float away, float screen, float field) { return tall*screen/(2*std::max(.2f, away)*std::tan(field*.5f)); }
struct Maps { int body, head; };                             // colour, normal, and roughness with hollows: three maps each
inline Maps mapsFor(int level, bool hero) { return hero ? Maps{4096, 2048} : level == 0 ? Maps{2048, 2048} : level == 1 ? Maps{1024, 512} : Maps{256, 256}; }
inline double megabytes(const Maps& m, int maps = 3) { return maps*(4.0/3)*((double)m.body*m.body + (double)m.head*m.head)/(1024*1024); }      // one byte a texel (BC7, BC5) and the smaller copies
struct Cost { int people[3] = {}; double triangles = 0, maps = 0, points = 0; };
// `away`: metres to everyone, `sets`: different skins loaded near by; one hero. The far copies are part of the near sets, so they cost nothing more.
inline Cost costOf(const std::vector<float>& away, float screen, float field, int sets) {
    Cost c; for (float a : away) { const int l = levelFor(pixelsOf(1.75f, a, screen, field)); ++c.people[l]; c.triangles += kLevels[l].triangles; }
    static const int points[3] = {91984, 23802, 6367}; for (int l = 0; l < 3; ++l) c.points += c.people[l]*points[l]*32.0/(1024*1024);      // own shape of each: place, normal, tangent, 32 bytes
    c.maps = megabytes(mapsFor(0, true)) + sets*megabytes(mapsFor(0, false)); return c;
}
