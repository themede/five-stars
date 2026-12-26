// Shared by the offline Forge baker and the runtime. Sizes are physical
// periods in metres. Panels use one complete image on a unit box.
#pragma once
namespace pm::tiles {
// deep: metres from the lowest to the highest point of tile_Height.png, 0 = flat.
// across, rows: the bricks or blocks of one repeat, odd rows shifted by half a
// unit; across < 0: every sixth row is of headers, twice as many. The shader
// draws every unit from a random place of the tile, so a wall never repeats.
struct Tile { const char* name; float metres; int size; float deep = 0; int across = 0, rows = 0; };

// ---- walls (forge/lib/materials/walls.h)
inline constexpr Tile brick    {"brick",    2.40f, 2048, .014f, -10, 30};
inline constexpr Tile stone    {"limestone",2.40f, 2048, .012f, 4, 8};
inline constexpr Tile plaster  {"plaster",  3.20f, 2048, .008f};
inline constexpr Tile iron     {"iron",      .80f, 1024};
inline constexpr Tile window   {"window",   1.00f, 1024};
inline constexpr Tile storefront {"storefront", 1.0f, 1024};
inline constexpr Tile door     {"door",     1.00f, 1024};
inline constexpr Tile brownstone {"brownstone", 2.40f, 2048, .012f, 3, 6};
inline constexpr Tile brickpaint {"brickpaint", 2.40f, 2048, .014f, -10, 30};
inline constexpr Tile concrete {"castconcrete", 2.40f, 2048, .014f};
inline constexpr Tile glazedtile {"glazedtile", 1.20f, 2048, .007f, 8, 16};
inline constexpr Tile corrugated {"corrugated", 1.20f, 1024};
inline constexpr Tile brushedsteel {"brushedsteel", .80f, 1024};
inline constexpr Tile rollgate {"rollgate", 1.20f, 1024};
inline constexpr Tile awning   {"awning",   1.20f, 2048};   // neutral, the shop gives the colour
inline constexpr Tile facebrick {"facebrick", 2.40f, 2048, .010f, 12, 36};   // flats and offices; neutral, the house gives the colour
// ---- end of walls


// ---- ground (forge/lib/materials/ground.h)
inline constexpr Tile pavement {"sidewalk", 3.60f, 2048};
inline constexpr Tile plaza    {"pavers",   4.80f, 2048};
inline constexpr Tile asphalt  {"asphalt",  3.20f, 2048};
inline constexpr Tile soil     {"soil",     2.00f, 1024};
inline constexpr Tile lawn     {"lawn",     1.20f, 1024};
inline constexpr Tile setts    {"setts",    2.40f, 2048};   // split granite blocks of an old street
inline constexpr Tile hexes    {"hexpavers",2.80f, 2048};   // hexagonal asphalt blocks along a park
inline constexpr Tile gravel   {"gravel",   1.60f, 1024};
inline constexpr Tile leaves   {"leaves",   2.00f, 2048};   // fallen leaves over soil
inline constexpr Tile patched  {"asphalt_patched", 4.80f, 2048}; // a trench closed with new mix, runs along u
inline constexpr Tile manhole  {"manhole",   .80f, 1024};   // one cover set in asphalt, for a box .8 m wide
// ---- end of ground


// ---- organic (forge/lib/materials/organic.h)
inline constexpr Tile wood     {"oak",      1.60f, 2048};
inline constexpr Tile bark     {"bark",      .80f, 1024};
inline constexpr Tile planeBark {"plane_bark", 1.60f, 2048};
inline constexpr Tile foliage  {"foliage",  1.20f, 1024};
inline constexpr Tile skin     {"skin",      .064f, 512};
inline constexpr Tile cloth    {"wool",      .096f, 512};
inline constexpr Tile denim    {"denim",     .080f, 512};
inline constexpr Tile leather  {"leather",   .080f, 512};
inline constexpr Tile hair     {"hair",      .060f, 512};
inline constexpr Tile greyPlanks    {"grey_planks",    2.40f, 2048};
inline constexpr Tile paintedPlanks {"painted_planks", 2.40f, 2048};
inline constexpr Tile walnut   {"walnut",   1.60f, 2048};
inline constexpr Tile jersey   {"jersey",    .036f, 512};
inline constexpr Tile canvas   {"canvas",    .080f, 512};
inline constexpr Tile tweed    {"tweed",     .096f, 512};
inline constexpr Tile corduroy {"corduroy",  .080f, 512};
inline constexpr Tile suede    {"suede",     .080f, 512};
inline constexpr Tile ivy      {"ivy",      1.60f, 2048};
inline constexpr Tile plywood  {"plywood",  2.44f, 2048};
// ---- end of organic


// ---- floors (forge/lib/materials/floors.h): laid in rolls or poured, neutral
inline constexpr Tile terrazzo {"terrazzo", 1.80f, 2048};
inline constexpr Tile carpet   {"carpet",   1.20f, 2048};
inline constexpr Tile linoleum {"linoleum", 2.00f, 2048};
inline constexpr Tile roofing  {"roofing",  6.00f, 2048};   // felt a metre wide, laps along u
inline constexpr Tile sand     {"sand",     3.00f, 2048};   // a dry beach, ripples and footprints
// ---- end of floors
} // namespace pm::tiles
