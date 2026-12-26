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

// ---- bricks (forge/lib/materials/bricks.h): the kinds beside the common red one
inline constexpr Tile brickburnt  {"brickburnt",  2.40f, 2048, .014f, -10, 30};   // first tenements, burnt headers
inline constexpr Tile brickorange {"brickorange", 2.40f, 2048, .014f, -10, 30};   // row houses, wide pale joints
inline constexpr Tile brickwhite  {"brickwhite",  2.40f, 2048, .010f, 12, 36};    // glazed, flats of the sixties
inline constexpr Tile brickiron   {"brickiron",   2.40f, 2048, .010f, 12, 36};    // near black, new flats
inline constexpr Tile brickroman  {"brickroman",  2.40f, 2048, .012f, 8, 48};     // long and low, golden, 1900
// ---- end of bricks
// ---- stones (forge/lib/materials/stones.h)
inline constexpr Tile rockface   {"rockface",   2.40f, 2048, .026f, 4, 8};    // split granite: foundations, park walls
inline constexpr Tile redgranite {"redgranite", 1.80f, 2048};                  // polished, the foot of a shop
inline constexpr Tile flamed     {"flamedgranite", 1.80f, 2048};               // steps, plinths, towers
inline constexpr Tile marble     {"marble",     2.40f, 2048};                  // lobbies, banks
inline constexpr Tile travertine {"travertine", 2.40f, 2048};                  // plazas, lobbies
inline constexpr Tile terracotta {"terracotta", 2.40f, 2048, .012f, 4, 8};     // glazed blocks, towers before 1930
inline constexpr Tile boardmarked{"boardmarked",2.40f, 2048};                  // concrete cast against boards
inline constexpr Tile pebbled    {"pebbled",    2.40f, 2048};                  // precast panels, washed stones
// ---- end of stones
// ---- walks (forge/lib/materials/walks.h): the pavements beside the common one
inline constexpr Tile walkold    {"walkold",    3.60f, 2048};                  // worn to its gravel: tenements
inline constexpr Tile walkdark   {"walkdark",   4.50f, 2048};                  // black mix with a glitter: office avenues
inline constexpr Tile bluestone  {"bluestone",  3.60f, 2048};                  // split flags: row houses
// ---- end of walks
// ---- timber (forge/lib/materials/timber.h): wood out of doors. The first three are
// near white and take the tint of the house
inline constexpr Tile clapboard  {"clapboard",  2.40f, 2048};                  // lapped boards under old paint
inline constexpr Tile shingles   {"shingles",   2.40f, 2048};                  // asbestos cement, wavy edge
inline constexpr Tile vinyl      {"vinyl",      2.40f, 1024};                  // pressed panels
inline constexpr Tile planks     {"planks",     2.10f, 2048};                  // the boardwalk
inline constexpr Tile staves     {"staves",     1.60f, 1024};                  // tanks on the roofs, with their hoops
// ---- end of timber
// ---- metals (forge/lib/materials/metals.h): each with its own colour
inline constexpr Tile ironwork   {"ironwork",   1.00f, 1024};                  // black coats over rust: rails, fire escapes
inline constexpr Tile patina     {"patina",     2.40f, 1024};                  // copper roofs
inline constexpr Tile bronze     {"bronze",     1.00f, 1024};                  // doors, lamps
inline constexpr Tile spangled   {"spangled",   1.00f, 1024};                  // ducts, bins, poles
inline constexpr Tile zincsheet  {"zincsheet",  2.40f, 1024};                  // cornices, flat roofs
inline constexpr Tile treadplate {"treadplate", 0.80f, 1024};                  // cellar hatches, steps
// ---- end of metals
// ---- works (forge/lib/materials/works.h): kerbs, roofs, plain walls
inline constexpr Tile kerbstone  {"kerbstone",  2.40f, 1024};                  // eight courses, a stone each: see NyEdges
inline constexpr Tile silverroof {"silverroof", 6.00f, 2048};                  // aluminium paint over felt
inline constexpr Tile ballast    {"ballast",    2.40f, 1024};                  // river gravel on a roof
inline constexpr Tile stucco     {"stucco",     2.40f, 1024};                  // near white, takes the tint
inline constexpr Tile cinderblock{"cinderblock",2.40f, 1024};
inline constexpr Tile hoarding   {"hoarding",   2.44f, 1024};                  // two sheets of plywood, near white
// ---- end of works
// ---- rooms (forge/lib/materials/rooms.h): cloth, signs, floors and ceilings; all but the oak near white
inline constexpr Tile awningcloth{"awningcloth",1.20f, 1024};
inline constexpr Tile enamel     {"enamel",     1.60f, 1024};
inline constexpr Tile signboard  {"signboard",  1.60f, 1024};
inline constexpr Tile sheetlino  {"sheetlino",  2.40f, 1024};
inline constexpr Tile herringbone{"herringbone",1.80f, 2048};                  // oak sticks 7.5 x 45 cm
inline constexpr Tile pressedtin {"pressedtin", 1.22f, 1024};                  // squares of two feet
inline constexpr Tile dropceiling{"dropceiling",2.44f, 1024};                  // boards of two feet on rails
inline constexpr Tile hexmosaic  {"hexmosaic",  1.02f, 1024};
// ---- end of rooms
// ---- goods (forge/lib/materials/goods.h): what things in rooms are made of
inline constexpr Tile varnished  {"varnished",  1.20f, 1024};                  // walnut, mahogany
inline constexpr Tile softwood   {"softwood",   1.00f, 1024};                  // pine: crates, shelves
inline constexpr Tile chrome     {"chrome",      .80f, 512};
inline constexpr Tile goldleaf   {"goldleaf",    .64f, 1024};
inline constexpr Tile paper      {"paper",       .60f, 512};
inline constexpr Tile linen      {"linen",       .50f, 1024};
inline constexpr Tile hide       {"hide",        .60f, 1024};                  // seats
// ---- end of goods
// ---- street (forge/lib/materials/street.h)
inline constexpr Tile roofshingle{"roofshingle",2.40f, 1024};                  // sloped roofs, near white
inline constexpr Tile brickpave  {"brickpave",  2.40f, 2048};                  // herringbone, for squares
inline constexpr Tile moulded    {"moulded",     .60f, 512};                   // plastic, gloss paint
// ---- end of street
// ---- coats (forge/lib/materials/coats.h)
inline constexpr Tile steelpaint {"steelpaint", 1.20f, 1024};                  // any painted steel, near mid grey
inline constexpr Tile wallpaint  {"wallpaint",  2.40f, 2048};                  // the walls of rooms, near white
inline constexpr Tile stripepaper{"stripepaper",1.06f, 1024};                  // wallpaper, two lengths
inline constexpr Tile damask     {"damask",     1.06f, 1024};
inline constexpr Tile rustplate  {"rustplate",  1.20f, 1024};
inline constexpr Tile velvet     {"velvet",      .60f, 512};
inline constexpr Tile slateroof  {"slateroof",  2.40f, 1024};
inline constexpr Tile piertimber {"piertimber", 1.60f, 1024};                  // the grain runs up
inline constexpr Tile roadslab   {"roadslab",   4.80f, 2048};                  // concrete roadway: a slab
inline constexpr Tile wetsand    {"wetsand",    3.00f, 2048};
// ---- end of coats
// ---- halls (forge/lib/materials/halls.h)
inline constexpr Tile screed     {"screed",     3.60f, 2048};                  // polished concrete, cut every 1.8 m
inline constexpr Tile blackmarble{"blackmarble",2.40f, 2048};
inline constexpr Tile greenmarble{"greenmarble",2.40f, 2048};
inline constexpr Tile quarrytile {"quarrytile", 1.22f, 1024};
inline constexpr Tile figurecarpet{"figurecarpet",1.80f, 1024};                // near mid grey, two shades
inline constexpr Tile brightcopper{"brightcopper",.80f, 1024};
inline constexpr Tile blackrubber{"blackrubber", .60f, 512};
inline constexpr Tile wicker     {"wicker",      .30f, 512};
inline constexpr Tile wainscot   {"wainscot",   1.20f, 1024};                  // beaded boards, near white
inline constexpr Tile dressedstone{"dressedstone",1.80f, 1024};               // a column, a sill, a step: one stone
inline constexpr Tile brushpaint {"brushpaint",  .90f, 1024};                  // painted wood, near white; strokes along u
// ---- end of halls
// ---- lofts (forge/lib/materials/lofts.h)
inline constexpr Tile floorstrip {"floorstrip", 1.60f, 2048};                  // oak strips, along u
inline constexpr Tile rugfield   {"rugfield",   1.20f, 1024};                  // near mid grey
inline constexpr Tile baize      {"baize",       .60f, 512};
inline constexpr Tile slateboard {"slateboard", 1.80f, 1024};
inline constexpr Tile burlap     {"burlap",      .24f, 512};
inline constexpr Tile sienamarble{"sienamarble",2.40f, 2048};
inline constexpr Tile rosemarble {"rosemarble", 2.40f, 2048};
inline constexpr Tile plysheet   {"plysheet",   2.44f, 1024};
inline constexpr Tile tarpaulin  {"tarpaulin",  2.40f, 1024};
// ---- end of lofts
// ---- outer (forge/lib/materials/outer.h)
inline constexpr Tile woods      {"woods",     64.00f, 1024};                  // crowns of a far hill
inline constexpr Tile rivetplate {"rivetplate", 1.60f, 2048};                  // rows of rivets along u, 0.2 m apart
inline constexpr Tile quiltsteel {"quiltsteel",  .60f, 1024};
inline constexpr Tile blackbag   {"blackbag",    .90f, 1024};
// ---- end of outer
} // namespace pm::tiles
