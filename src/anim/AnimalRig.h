// =============================================================================
//  AnimalRig.h - the skeleton of a four legged (or winged) animal.
//
//  Same rules as the human rig next door: every bone has an identity local
//  rotation in bind pose, the body faces +Z, left is -X, and NOTHING outside
//  this file hard codes a length - the gait, the mesh and the AI all read the
//  bones back out of the bind pose. That is what lets one file describe a rat
//  and a deer: the numbers below are proportions, and the species table fills
//  them in.
//
//  The topology is the one a vertebrate actually has, because the shapes it
//  produces are not reachable from a "box with four sticks":
//
//      root - pelvis - loin - chest - withers - neck x2 - head - nose
//                   \- tail x4                    \- ears x2
//      front limb:  scapula - humerus - radius - metacarpus - paw - toe
//      hind limb:   femur   - tibia   - metatarsus - paw - toe
//
//  Three leg segments per limb, not two, is the whole reason a dog looks like a
//  dog: the ankle (hock) sits HIGH and points backwards while the knee points
//  forwards, so the hind leg is a Z and not an arc. Digitigrade animals stand
//  on the paw bone with the metacarpus vertical; unguligrade ones (goat, deer)
//  stand on the toe with a long cannon - and that is one number in the table,
//  not a second rig.
//
//  A winged animal reuses the front limb chain: scapula - humerus - forearm -
//  hand, spread along X instead of hanging down Y. Birds walk on the hind legs
//  and the front pair never touches the ground, so the gait skips them.
// =============================================================================
#pragma once
#include "Skeleton.h"

namespace pm {

// The shape of one species. Lengths are metres for the REFERENCE individual;
// joint placement is fractions, because that is what actually differs between
// families - a cat and a goat have the same bones at very different angles.
struct AnimalProportions {
    float shoulderHeight = 0.60f;   // ground -> withers. Everything scales off it.
    float bodyLength     = 0.70f;   // withers -> hip, along Z
    float bodyHalfWidth  = 0.11f;   // at the ribs
    float chestDepth     = 0.26f;   // belly -> back
    float neckLength     = 0.24f;
    float neckRise       = 0.55f;   // 0 = neck straight forward, 1 = straight up
    float headLength     = 0.20f;
    float headRise       = -0.10f;  // muzzle above (+) or below (-) the neck line
    float earLength      = 0.08f;
    float earSpread      = 0.35f;   // sideways lean of the ears, fraction of their length
    float tailLength     = 0.32f;
    float tailRise       = 0.30f;   // 0 = straight back, 1 = straight up
    float footLength     = 0.09f;   // paw joint -> toe tip

    // Where each limb hangs from. Y is a fraction of the shoulder height, Z a
    // fraction of the body length from the middle of the back (+ = head end).
    float shoulderYF = 0.74f, shoulderZF =  0.44f;   // the head of the humerus
    float hipYF      = 0.93f, hipZF      = -0.46f;   // ... and of the femur
    float pawYF      = 0.045f;                       // the paw joint above the ground

    // A LEG IS NOT A PAIR OF STICKS THAT REACHES THE FLOOR. It is three bones
    // folded into a zigzag, and the fold is the whole point: a leg that is 30%
    // longer than the animal is tall is what gives a stride somewhere to go.
    // Straighten it out in bind pose and every planted foot drags, because the
    // IK runs out of leg the moment the body has moved a hand's width over it.
    //
    // So the segments are given as proportions and as the angle each one makes
    // with the vertical, and the LENGTHS are whatever reaches the ground from
    // there. Small angles give the straight column of a deer; big ones give
    // the crouched zigzag of a cat or the folded legs of a bird.
    float frontSeg[3] = { 0.34f, 0.36f, 0.30f };     // humerus, radius, metacarpus
    float frontAng[3] = { 1.00f, 0.78f, 0.32f };     // radians from vertical
    float hindSeg[3]  = { 0.33f, 0.33f, 0.34f };     // femur, tibia, metatarsus
    float hindAng[3]  = { 1.00f, 1.00f, 0.40f };

    float stanceHalfWidth = 0.10f;  // centre line -> a foot, metres

    bool  winged   = false;
    float wingSpan = 0.0f;          // tip to tip, metres
    float wingChord = 0.0f;         // front to back at the shoulder
};

// Leg identity, shared with the gait: the order the footfall tables are in.
enum AnimalLeg : int { LegFL = 0, LegFR = 1, LegHL = 2, LegHR = 3, LegCount = 4 };

struct AnimalRig {
    Skeleton skel;
    AnimalProportions prop;
    float scale = 1.0f;             // this individual against the species reference

    int root = -1, pelvis = -1, loin = -1, chest = -1, withers = -1;
    int neckA = -1, neckB = -1, head = -1, nose = -1;
    int ear[2]  = { -1, -1 };
    int tail[4] = { -1, -1, -1, -1 };

    // Front limb - legs, or wings when prop.winged.
    int scapula[2] = { -1, -1 };
    int upperarm[2] = { -1, -1 };    // humerus
    int forearm[2]  = { -1, -1 };    // radius, or the wing forearm
    int fcannon[2]  = { -1, -1 };    // metacarpus, or the hand that carries the primaries
    int fpaw[2]     = { -1, -1 };    // -1 on a winged animal
    int ftoe[2]     = { -1, -1 };

    int femur[2] = { -1, -1 };
    int tibia[2] = { -1, -1 };
    int hcannon[2] = { -1, -1 };     // metatarsus
    int hpaw[2]  = { -1, -1 };
    int htoe[2]  = { -1, -1 };

    // Empty attach nodes. Same rule as the human: deform indices stay put,
    // saddles / packs / bits get a named parent they can ride later.
    int sockSaddle = -1, sockPack = -1, sockMouth = -1;
    int sockHarness = -1, sockRider = -1;

    // Support locators (Bone::locator): plants under the contact bone, look
    // along the muzzle, COM in the trunk. Winged animals skip front plants
    // and grow wingtips on the hand bones instead.
    int sockPlant[4] = { -1, -1, -1, -1 };
    int sockLook = -1, sockCom = -1;
    int sockWingtip[2] = { -1, -1 };

    // Measured off the bind pose so no downstream file repeats a constant.
    float shoulderHeight = 0.0f, bodyLength = 0.0f, halfWidth = 0.0f;
    float shoulderY = 0.0f, hipY = 0.0f, withersY = 0.0f;
    float upperLen = 0.0f, foreLen = 0.0f, fcannonLen = 0.0f, fpawLen = 0.0f;
    float femurLen = 0.0f, tibiaLen = 0.0f, hcannonLen = 0.0f, hpawLen = 0.0f;
    float frontReach = 0.0f, hindReach = 0.0f;   // total leg length, straightened out
    float frontDrop = 0.0f, hindDrop = 0.0f;     // ... and how far it has to reach down
    float shoulderZ = 0.0f, hipZ = 0.0f;
    float frontPawZ = 0.0f, hindPawZ = 0.0f;     // where the feet stand, not the joints
    // How far fore and aft a foot may be from under its own joint before the
    // leg runs out. This is what the gait clips its stance travel to.
    float frontExcursion = 0.0f, hindExcursion = 0.0f;
    float stanceHalfWidth = 0.0f;
    float bodyMidY = 0.0f;                        // height of the spine line

    void build(const AnimalProportions& p, float sizeScale = 1.0f);
    bool winged() const { return prop.winged; }

    // Which bone a leg index hangs its foot off, for whoever wants to draw it.
    int  pawBone(int leg) const;
    int  limbRoot(int leg) const;    // the joint the two bone IK starts at
    // The bone that actually meets the ground: toe if the rig has one, else paw.
    int  contactBone(int leg) const;
};

} // namespace pm
