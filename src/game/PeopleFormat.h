// =============================================================================
//  PeopleFormat.h - what tools/people writes and src/game/People reads.
//
//  people.mesh is a LIBRARY OF PARTS, not of people: heads, hair, shirts,
//  trousers, shoes, bags. Every part is authored on the reference rig in bind
//  pose, unwrapped into one slice of a texture array, weighted to the 26 deform
//  bones and carried at three levels of detail. A person is a handful of parts
//  merged into one mesh when they first walk on, so they cost one draw call and
//  no two of them have to be the same.
//
//  A part may come in several SHAPES - the same vertices in other places. That
//  is how heads work: twelve faces per sex share one topology, so any blend of
//  them is a face too.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

const uint32_t kPeopleMagic   = 0x4C504D50u;   // "PMPL"
const uint32_t kPeopleVersion = 7u;
const int      kPeopleLods    = 3;
const int      kPeopleRegions = 16;

// 40 bytes. The colour is not here: it is looked up by region in the person's
// own palette, which is what lets one shirt be any shirt.
struct PersonVertex {
    Vec3     pos;
    int8_t   nrm[4]    = { 0, 127, 0, 0 };
    int8_t   tan[4]    = { 127, 0, 0, 127 };    // w handedness
    uint16_t uv[2]     = { 0, 0 };              // 0..1 of the atlas slice
    uint8_t  bone[4]   = { 0, 0, 0, 0 };
    uint8_t  weight[4] = { 255, 0, 0, 0 };
    uint8_t  mat[4]    = { 0, 0, 255, 0 };      // region, slice, ao, class
    // What moves on its own. On a face: jaw, upper lid, lower lid, zone (0 brow
    // .. 128 beard .. 255 scalp). On a hand: finger 1..5, knuckle, middle joint.
    uint8_t  anim[4]   = { 0, 0, 0, 0 };
};
static_assert(sizeof(PersonVertex) == 40, "PersonVertex is written to disk as is");

// Where a part gets its colour from. Index into the palette of one person.
enum PersonRegion : uint8_t {
    prSkin = 0, prHair, prEye, prMouth,
    prTopA, prTopB,            // outer layer and its trim
    prInner,                   // what shows under an open jacket
    prBottomA, prBottomB,
    prShoeA, prShoeB,
    prHatA, prBagA,
    prScarf,                   // scarf, tie
    prMetal,
    prDirect                   // painted in its own colour
};

// How it is shaded. Fabrics differ only in the weave that tiles over them.
enum PersonClass : uint8_t {
    pcSkin = 0, pcHairCard, pcHairSolid, pcEye, pcTeeth, pcMouth, pcLash,
    pcKnit = 8, pcCotton, pcDenim, pcWool, pcNylon, pcLeather, pcRubber, pcMetal, pcPlastic, pcSatin, pcGlass
};

enum PersonSlot : uint8_t {
    psHead = 0, psHair, psBeard, psBodySkin, psHands, psTop, psInner, psBottom, psShoes,
    psHat, psGlasses, psBag, psNeck, psGear, psSlotCount
};

// One record per part; the shapes and LODs follow in the file.
struct PersonPartHeader {
    char     name[32];
    uint8_t  slot;
    uint8_t  sex;          // 1 men, 2 women, 3 both
    uint8_t  shapes;       // 1, or how many blendable shapes
    uint8_t  pad;
    uint32_t flags;        // PersonPartFlags
};
enum PersonPartFlags : uint32_t {
    pfCoversNeck   = 1,    // a collar, a hood or a scarf takes the hair inside it
    pfShortSleeve  = 2,    // needs forearms
    pfSleeveless   = 4,    // needs whole arms
    pfOpenNeck     = 8,    // needs a chest
    pfBareLegs     = 16,   // needs legs
    pfBareCalves   = 32,
    pfOpenFront    = 64,   // needs something worn under it
    pfTucked       = 128,  // goes inside the trousers
    pfLongHair     = 256,
    pfCapSafe      = 512,  // hair that fits under a hat
    pfBald         = 1024,
    pfLongCoat     = 2048, // hangs below the hip, hides back pockets
    pfSkirt        = 4096,
    pfDress        = 8192, // a top that brings its own skirt
    pfShorts       = 16384
};

// Per shape of a head: where its eyes and jaw are, so the shader can move them.
struct PersonFaceRig {
    float eyeL[3], eyeR[3];     // centres, bind pose
    float eyeRadius;
    float jaw[3];               // hinge
    float lidOpen;              // radians between the margins
    float age;                  // 0..1
    float tone;                 // 0..3, which palette of complexions it belongs to
    float pad;
};

} // namespace pm
