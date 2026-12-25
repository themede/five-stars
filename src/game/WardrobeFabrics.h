// =============================================================================
//  WardrobeFabrics.h - the cloths clothes are made of, and the patterns on them.
//
//  A fabric is a small tile of real structure (yarn loops, a twill, leather
//  grain) made by forge/recipes/person/wardrobe/fabrics.h; it has no colour.
//  A pattern is drawn by shaders/cloth.hlsl over the pieces of the garment.
// =============================================================================
#pragma once

namespace pm {

enum FabricId {
    FAB_JERSEY, FAB_PIQUE, FAB_RIB, FAB_FLEECE, FAB_POPLIN, FAB_OXFORD, FAB_TWILL, FAB_DENIM,
    FAB_CORD, FAB_FLANNEL, FAB_KNIT, FAB_CHUNKY, FAB_CABLE, FAB_LEATHER, FAB_GRAIN, FAB_SUEDE,
    FAB_RIPSTOP, FAB_NYLON, FAB_MELTON, FAB_TWEED, FAB_CANVAS, FAB_MESH, FAB_RUBBER, FAB_METAL,
    FAB_SHERPA, FAB_LINEN, FAB_SATIN, FAB_WEBBING, FAB_ZIP, FAB_STRAW, FAB_CREASE, FAB_PLASTIC,
    FAB_COUNT
};

// Metres one tile covers, and how the cloth takes light: roughness, the sheen
// of its loose fibres, how hard the relief is pushed.
struct FabricInfo { const char* name; float lx, ly, rough, sheen, bump; };
static const FabricInfo kFabrics[FAB_COUNT] = {
    { "jersey",  .0320f, .0324f, .86f, .55f, .55f }, { "pique",   .0288f, .0288f, .84f, .50f, .80f },
    { "rib",     .0237f, .0240f, .87f, .60f, .85f }, { "fleece",  .0352f, .0342f, .92f, .95f, .55f },
    { "poplin",  .0256f, .0256f, .72f, .25f, .45f }, { "oxford",  .0256f, .0256f, .80f, .35f, .70f },
    { "twill",   .0240f, .0240f, .78f, .35f, .75f }, { "denim",   .0312f, .0312f, .84f, .30f, .85f },
    { "cord",    .0256f, .0256f, .88f, .95f, 1.0f }, { "flannel", .0300f, .0300f, .93f, 1.0f, .50f },
    { "knit",    .0304f, .0308f, .88f, .80f, .85f }, { "chunky",  .0440f, .0420f, .90f, .90f, 1.0f },
    { "cable",   .0880f, .0880f, .90f, .85f, 1.0f }, { "leather", .0320f, .0320f, .43f, .00f, .55f },
    { "grain",   .0420f, .0420f, .47f, .00f, .80f }, { "suede",   .0400f, .0400f, .95f, 1.0f, .60f },
    { "ripstop", .0240f, .0240f, .50f, .15f, .60f }, { "nylon",   .0256f, .0256f, .40f, .20f, .35f },
    { "melton",  .0400f, .0400f, .94f, 1.0f, .55f }, { "tweed",   .0384f, .0384f, .92f, .80f, .85f },
    { "canvas",  .0264f, .0264f, .88f, .30f, .90f }, { "mesh",    .0300f, .0300f, .62f, .30f, .80f },
    { "rubber",  .0400f, .0400f, .72f, .00f, .40f }, { "metal",   .0400f, .0400f, .28f, .00f, .20f },
    { "sherpa",  .0600f, .0600f, .96f, 1.0f, 1.0f }, { "linen",   .0288f, .0288f, .82f, .30f, .85f },
    { "satin",   .0256f, .0256f, .30f, .45f, .22f }, { "webbing", .0240f, .0240f, .70f, .20f, 1.0f },
    { "zip",     .0130f, .0256f, .38f, .00f, 1.0f }, { "straw",   .0400f, .0400f, .70f, .05f, 1.0f },
    { "crease",  .3000f, .3000f, 1.0f, .00f, 1.0f }, { "plastic", .0400f, .0400f, .32f, .00f, .25f },
};

enum PatternId {
    PAT_NONE, PAT_WEAVE, PAT_STRIPE_H, PAT_STRIPE_V, PAT_TARTAN, PAT_GINGHAM, PAT_DOTS, PAT_CAMO, PAT_FLORAL,
    PAT_FAIRISLE, PAT_ARGYLE, PAT_CHESTBAND, PAT_WINDOWPANE, PAT_HOUNDSTOOTH, PAT_TIEDYE, PAT_PRINT_SUN,
    PAT_PRINT_NUMBER, PAT_PRINT_WAVE, PAT_LEOPARD, PAT_BLOCKS, PAT_FADE, PAT_DENIM, PAT_SNOWFLAKE, PAT_PAISLEY,
    PAT_SPLASH, PAT_SIDESTRIPE, PAT_BAYADERE, PAT_REFLECT, PAT_PRINT_PEAKS, PAT_COUNT
};

} // namespace pm
